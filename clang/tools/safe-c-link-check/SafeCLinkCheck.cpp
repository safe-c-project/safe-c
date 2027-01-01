//===- SafeCLinkCheck.cpp - check that Safe C files agree on shared types -===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// C links by name, so two files can declare one function, variable or struct
// differently and every check in both is fooled. With -fsafe-c-link-records
// each object describes the types it shares, in the section .safec.link (ELF)
// or __DATA,__safec_link (Mach-O), and this tool compares them.
//
// Each object also references __safec_link_checked.<hash of its records>. Only
// the stamp this tool writes on success defines that symbol, so a link that
// skipped the check, or checked other contents, fails in any linker.
//
// A section holds one block per source file, several after 'ld -r'. A block is
// lines of text, with fields separated by one space:
//
//   T <hash> <source file>        first; the hash is of all that follows it
//   D <symbol> <type> [<tag>...]  this file defines symbol; one line for each
//                                 hash of a type that a user may declare it as
//   U <symbol> <type> [<tag>...]  this file uses it, declared with this type
//   S <tag> <contents> [<tag>...] what this file knows of a struct, union or
//                                 enum: the hash of its definition, or '-' if
//                                 only declared, and the tags its fields name
//   E                             last
//
// The tags on D and U lines are those the symbol's own type names. A space,
// control character or '%' in a name is %XX. "X#2" is a second type named X in
// one file, and "typedef:X" a struct whose only name is the typedef X.
//
// Anything else is an error: a block that is skipped is a file not checked.
//
//===----------------------------------------------------------------------===//

#include "llvm/ADT/DenseMap.h"
#include "llvm/ADT/StringExtras.h"
#include "llvm/ADT/StringMap.h"
#include "llvm/ADT/StringSet.h"
#include "llvm/BinaryFormat/Magic.h"
#include "llvm/Object/Archive.h"
#include "llvm/Object/MachO.h"
#include "llvm/Object/ObjectFile.h"
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/FileSystem.h"
#include "llvm/Support/InitLLVM.h"
#include "llvm/Support/MemoryBuffer.h"
#include "llvm/Support/StringSaver.h"
#include "llvm/Support/ToolOutputFile.h"
#include "llvm/Support/WithColor.h"
#include "llvm/Support/xxhash.h"

using namespace llvm;

namespace {

enum class StampFormat { Asm, Args };

cl::OptionCategory Category("safe-c-link-check options");
cl::list<std::string> Inputs(cl::Positional, cl::OneOrMore,
                             cl::desc("<objects and archives>"),
                             cl::cat(Category));
cl::opt<std::string> Output("o", cl::Required, cl::value_desc("file"),
                            cl::desc("Write the stamp here"),
                            cl::cat(Category));
cl::opt<StampFormat>
    Format("format", cl::desc("What the stamp is"), cl::init(StampFormat::Asm),
           cl::values(clEnumValN(StampFormat::Asm, "asm",
                                 "assembly to compile and link in (default)"),
                      clEnumValN(StampFormat::Args, "args",
                                 "arguments for an ELF linker, one per line")),
           cl::cat(Category));

struct Block {
  StringRef Source;
  StringRef Hash;
};

/// A D or U line.
struct Mention {
  unsigned Symbol;
  unsigned Block;
  uint64_t Type;
};

/// One file's view of one struct, union or enum.
struct Node {
  unsigned Block;
  /// Its name as an index, without a "#2": what other files know it by.
  unsigned Tag;
  uint64_t Contents;
  bool Defined;
};

/// A tag that a node's fields name, and the same file's node for it.
struct Edge {
  unsigned Tag;
  unsigned Node;
};

class Checker {
public:
  /// Adds the blocks of one section.
  Error addRecords(StringRef Section);
  void check();

  ArrayRef<Block> blocks() const { return Blocks; }
  ArrayRef<std::string> errors() const { return Errors; }

private:
  Error addBlock(StringRef &Rest);
  void checkSymbols();
  void checkStructs();
  unsigned find(unsigned N);
  void join(unsigned A, unsigned B);
  void report(const Twine &Message);
  std::string source(unsigned Block) const;

  BumpPtrAllocator Alloc;
  StringSaver Saver{Alloc};
  std::vector<Block> Blocks;
  StringSet<> SeenBlocks;

  StringMap<unsigned> SymbolIndex;
  std::vector<StringRef> Symbols;
  std::vector<Mention> Defs, Uses;

  /// Names as written ("X#2") and, for each, the index of the plain name.
  StringMap<unsigned> TagIndex;
  std::vector<StringRef> Tags;
  std::vector<unsigned> PlainTag;
  /// For each name, its node in the block being read, if that is NodeBlock.
  std::vector<unsigned> NodeOfTag, NodeBlock;

  std::vector<Node> Nodes;
  /// Union-find over Nodes. Edges is meaningful for a root: what the group's
  /// definitions name, sorted by tag, with one node standing for each.
  std::vector<unsigned> Parent;
  std::vector<std::vector<Edge>> Edges;
  /// For each symbol and tag, the first node a mention of the symbol gave.
  DenseMap<std::pair<unsigned, unsigned>, unsigned> SymbolNode;
  /// Nodes that can be handed the same struct.
  std::vector<std::pair<unsigned, unsigned>> Joins;

  std::vector<std::string> Errors;
  StringSet<> Reported;

  unsigned internTag(StringRef Name);
};

} // namespace

static Error malformed(const Twine &Why) {
  return createStringError("malformed Safe C link records: " + Why);
}

static std::string decode(StringRef S) {
  std::string Out;
  for (size_t I = 0; I < S.size(); ++I) {
    if (S[I] == '%' && I + 2 < S.size() && isHexDigit(S[I + 1]) &&
        isHexDigit(S[I + 2])) {
      Out += char(hexFromNibbles(S[I + 1], S[I + 2]));
      I += 2;
    } else {
      Out += S[I];
    }
  }
  return Out;
}

static bool parseHash(StringRef S, uint64_t &Out) {
  return !S.empty() && S.size() <= 16 && all_of(S, [](char C) {
    return isDigit(C) || (C >= 'A' && C <= 'F');
  }) && !S.getAsInteger(16, Out);
}

unsigned Checker::internTag(StringRef Name) {
  auto [It, New] = TagIndex.try_emplace(Name, Tags.size());
  if (!New)
    return It->second;
  unsigned I = It->second;
  Tags.push_back(It->first());
  PlainTag.push_back(I);
  NodeOfTag.push_back(0);
  NodeBlock.push_back(~0u);
  if (size_t Hash = Name.find('#'); Hash != StringRef::npos) {
    // (This can grow the vectors.)
    unsigned Plain = internTag(Name.take_front(Hash));
    PlainTag[I] = Plain;
  }
  return I;
}

Error Checker::addRecords(StringRef Section) {
  // The caller's file is gone by the time names are printed.
  StringRef Rest = Saver.save(Section);
  while (true) {
    // A linker may pad between the sections it puts together.
    Rest = Rest.ltrim('\0');
    if (Rest.empty())
      return Error::success();
    if (Error E = addBlock(Rest))
      return E;
  }
}

Error Checker::addBlock(StringRef &Rest) {
  if (!Rest.consume_front("T "))
    return malformed("a block does not start with a 'T' line");
  uint64_t Expected;
  auto [HashText, AfterHash] = Rest.split(' ');
  if (!parseHash(HashText, Expected))
    return malformed("a 'T' line has no hash");
  size_t End = AfterHash.find("\nE\n");
  if (End == StringRef::npos)
    return malformed("a block has no end");
  StringRef Body = AfterHash.take_front(End + 3);
  Rest = AfterHash.drop_front(Body.size());
  if (xxh3_64bits(Body) != Expected)
    return malformed("a block's contents do not match its hash");
  // The same file twice adds nothing.
  if (!SeenBlocks.insert(HashText).second)
    return Error::success();

  SmallVector<StringRef, 0> Lines;
  Body.drop_back(3).split(Lines, '\n');
  const unsigned B = Blocks.size();
  Blocks.push_back({Lines[0], HashText});
  const unsigned FirstNode = Nodes.size();

  // S lines first: the others refer to them.
  bool SameName = false;
  for (StringRef L : drop_begin(Lines)) {
    auto Bad = [&](const Twine &Why) {
      return malformed(Why + " in '" + L + "'");
    };
    SmallVector<StringRef, 8> F;
    L.split(F, ' ');
    if (F.size() < 3 || any_of(F, [](StringRef S) { return S.empty(); }))
      return Bad("missing field");
    uint64_t Hash = 0;
    bool Defined = parseHash(F[2], Hash);
    if (F[0] == "D" || F[0] == "U") {
      if (!Defined)
        return Bad("bad hash");
      continue;
    }
    if (F[0] != "S")
      return Bad("unknown kind of line");
    if (!Defined && F[2] != "-")
      return Bad("bad hash");
    unsigned T = internTag(F[1]);
    if (NodeBlock[T] == B)
      return Bad("struct described twice");
    NodeBlock[T] = B;
    NodeOfTag[T] = Nodes.size();
    SameName |= PlainTag[T] != T;
    Nodes.push_back({B, PlainTag[T], Hash, Defined});
    Parent.push_back(Parent.size());
  }
  Edges.resize(Nodes.size());

  auto NodeFor = [&](StringRef Name) -> std::optional<unsigned> {
    auto It = TagIndex.find(Name);
    if (It == TagIndex.end() || NodeBlock[It->second] != B)
      return std::nullopt;
    return NodeOfTag[It->second];
  };
  for (StringRef L : drop_begin(Lines)) {
    SmallVector<StringRef, 8> F;
    L.split(F, ' ');
    SmallVector<unsigned, 8> Named;
    for (StringRef Name : drop_begin(F, 3)) {
      std::optional<unsigned> N = NodeFor(Name);
      if (!N)
        return malformed("no 'S' line for '" + Name + "', named in '" + L +
                         "'");
      Named.push_back(*N);
    }
    if (F[0] == "S") {
      unsigned N = *NodeFor(F[1]);
      if (!Nodes[N].Defined && !Named.empty())
        return malformed("fields without a definition in '" + L + "'");
      for (unsigned To : Named)
        Edges[N].push_back({Nodes[To].Tag, To});
      continue;
    }
    auto [It, New] = SymbolIndex.try_emplace(F[1], Symbols.size());
    if (New)
      Symbols.push_back(It->first());
    uint64_t Type;
    parseHash(F[2], Type);
    (F[0] == "D" ? Defs : Uses).push_back({It->second, B, Type});
    for (unsigned N : Named) {
      auto [First, NewTag] =
          SymbolNode.try_emplace({It->second, Nodes[N].Tag}, N);
      if (!NewTag)
        Joins.push_back({First->second, N});
    }
  }
  if (!SameName)
    return Error::success();
  // Two types of one name in one file: C23 makes them compatible if their
  // definitions are the same, or if one has none, so they can be one type to
  // the rest of the program.
  DenseMap<unsigned, SmallVector<unsigned, 2>> ByTag;
  for (unsigned N = FirstNode; N < Nodes.size(); ++N)
    ByTag[Nodes[N].Tag].push_back(N);
  for (const auto &[Tag, Same] : ByTag)
    for (unsigned X : Same)
      for (unsigned Y : Same)
        if (X < Y && (!Nodes[X].Defined || !Nodes[Y].Defined ||
                      Nodes[X].Contents == Nodes[Y].Contents))
          Joins.push_back({X, Y});
  return Error::success();
}

unsigned Checker::find(unsigned N) {
  while (Parent[N] != N)
    N = Parent[N] = Parent[Parent[N]];
  return N;
}

/// Puts A and B in one group. Two definitions in a group hand each other what
/// their fields name as well, so this goes on until nothing more follows.
void Checker::join(unsigned A, unsigned B) {
  SmallVector<std::pair<unsigned, unsigned>, 16> Todo = {{A, B}};
  while (!Todo.empty()) {
    auto [X, Y] = Todo.pop_back_val();
    X = find(X);
    Y = find(Y);
    if (X == Y)
      continue;
    if (Edges[X].size() < Edges[Y].size())
      std::swap(X, Y);
    Parent[Y] = X;
    std::vector<Edge> From = std::exchange(Edges[Y], {});
    // Files that agree on a struct agree on the tags in it, so the lists are
    // equal and nothing is copied, except in a program with an error.
    bool Missing = false;
    auto Into = Edges[X].begin(), End = Edges[X].end();
    for (const Edge &E : From) {
      while (Into != End && Into->Tag < E.Tag)
        ++Into;
      if (Into != End && Into->Tag == E.Tag)
        Todo.push_back({Into->Node, E.Node});
      else
        Missing = true;
    }
    if (!Missing)
      continue;
    std::vector<Edge> Merged;
    std::set_union(Edges[X].begin(), Edges[X].end(), From.begin(), From.end(),
                   std::back_inserter(Merged),
                   [](const Edge &L, const Edge &R) { return L.Tag < R.Tag; });
    Edges[X] = std::move(Merged);
  }
}

std::string Checker::source(unsigned Block) const {
  return decode(Blocks[Block].Source);
}

void Checker::report(const Twine &Message) {
  std::string S = Message.str();
  if (Reported.insert(S).second)
    Errors.push_back(std::move(S));
}

/// Every use is answered by a definition with the type it was declared with.
void Checker::checkSymbols() {
  auto BySymbol = [](const Mention &L, const Mention &R) {
    return L.Symbol < R.Symbol;
  };
  // Stable, so that one block's lines for a symbol stay together.
  stable_sort(Defs, BySymbol);
  for (const Mention &U : Uses) {
    auto [I, End] = std::equal_range(Defs.begin(), Defs.end(), U, BySymbol);
    if (I == End) {
      report("'" + decode(Symbols[U.Symbol]) + "' is used by " +
             source(U.Block) + ", and no Safe C file defines it");
      continue;
    }
    // Two archive members can define one symbol, and nothing here says which
    // the linker takes, so each has to answer.
    while (I != End) {
      const unsigned Definer = I->Block;
      bool Answers = false;
      for (; I != End && I->Block == Definer; ++I)
        Answers |= I->Type == U.Type;
      if (!Answers)
        report("'" + decode(Symbols[U.Symbol]) + "' is declared in " +
               source(U.Block) + " with another type than " + source(Definer) +
               " defines");
    }
  }
}

/// Files that can hand each other a struct agree on what is in it.
void Checker::checkStructs() {
  auto ByTag = [](const Edge &L, const Edge &R) { return L.Tag < R.Tag; };
  for (std::vector<Edge> &E : Edges) {
    stable_sort(E, ByTag);
    // One struct can name both "X" and "X#2".
    for (size_t I = 1; I < E.size(); ++I)
      if (E[I - 1].Tag == E[I].Tag)
        Joins.push_back({E[I - 1].Node, E[I].Node});
    E.erase(llvm::unique(
                E, [](const Edge &L, const Edge &R) { return L.Tag == R.Tag; }),
            E.end());
  }
  for (auto [A, B] : Joins)
    join(A, B);

  constexpr unsigned None = ~0u;
  std::vector<unsigned> FirstDefinition(Nodes.size(), None);
  for (unsigned N = 0; N < Nodes.size(); ++N) {
    if (!Nodes[N].Defined)
      continue;
    unsigned &First = FirstDefinition[find(N)];
    if (First == None) {
      First = N;
      continue;
    }
    if (Nodes[First].Contents == Nodes[N].Contents)
      continue;
    StringRef Tag = Tags[Nodes[N].Tag];
    bool IsTypedef = Tag.consume_front("typedef:");
    report(source(Nodes[First].Block) + " and " + source(Nodes[N].Block) +
           " define " + (IsTypedef ? "" : "struct ") + decode(Tag) +
           " differently and pass it between them");
  }
}

void Checker::check() {
  checkSymbols();
  checkStructs();
}

/// Reads the records in an object, or in every object of an archive. Anything
/// else (a shared library, a linker script, bitcode) has none to read; what it
/// leaves out of the stamp fails to link.
static Error readInput(MemoryBufferRef Buffer, Checker &C,
                       std::optional<bool> &IsMachO) {
  file_magic Magic = identify_magic(Buffer.getBuffer());
  if (Magic == file_magic::archive) {
    Expected<std::unique_ptr<object::Archive>> A =
        object::Archive::create(Buffer);
    if (!A)
      return A.takeError();
    Error Err = Error::success();
    for (const object::Archive::Child &Child : (*A)->children(Err)) {
      Expected<MemoryBufferRef> Member = Child.getMemoryBufferRef();
      Error E = Member ? readInput(*Member, C, IsMachO) : Member.takeError();
      if (E) {
        consumeError(std::move(Err));
        return Member ? createStringError("member '" +
                                          Member->getBufferIdentifier() +
                                          "': " + toString(std::move(E)))
                      : std::move(E);
      }
    }
    return Err;
  }
  if (Magic != file_magic::elf_relocatable && Magic != file_magic::macho_object)
    return Error::success();
  Expected<std::unique_ptr<object::ObjectFile>> O =
      object::ObjectFile::createObjectFile(Buffer);
  if (!O)
    return O.takeError();
  if (!IsMachO)
    IsMachO = (*O)->isMachO();
  for (const object::SectionRef &S : (*O)->sections()) {
    Expected<StringRef> Name = S.getName();
    if (!Name)
      return Name.takeError();
    if (*Name != ((*O)->isMachO() ? "__safec_link" : ".safec.link"))
      continue;
    Expected<StringRef> Contents = S.getContents();
    if (!Contents)
      return Contents.takeError();
    if (Error E = C.addRecords(*Contents))
      return E;
  }
  return Error::success();
}

static void writeStamp(raw_ostream &OS, ArrayRef<Block> Blocks, bool IsMachO) {
  if (Format == StampFormat::Args) {
    for (const Block &B : Blocks)
      OS << "--defsym=__safec_link_checked." << B.Hash << "=0\n";
    return;
  }
  OS << (IsMachO ? ".section __TEXT,__const\n" : ".section .rodata,\"a\"\n");
  for (const Block &B : Blocks) {
    std::string Name =
        ((IsMachO ? "___safec_link_checked." : "__safec_link_checked.") +
         B.Hash)
            .str();
    OS << ".globl " << Name << "\n";
    if (!IsMachO)
      OS << ".type " << Name << ", %object\n.size " << Name << ", 1\n";
    OS << Name << ":\n.byte 0\n";
  }
  if (!IsMachO)
    OS << ".section .note.GNU-stack,\"\",%progbits\n";
}

int main(int argc, char **argv) {
  InitLLVM X(argc, argv);
  cl::HideUnrelatedOptions(Category);
  cl::ParseCommandLineOptions(
      argc, argv,
      "Checks that Safe C files built with -fsafe-c-link-records agree on the "
      "types they share\n");
  // A stamp from an earlier run must not look like this run's.
  if (Output != "-")
    (void)sys::fs::remove(Output);

  Checker C;
  std::optional<bool> IsMachO;
  bool Failed = false;
  auto Fail = [&](const Twine &Message) {
    WithColor::error(errs(), "safe-c-link-check") << Message << "\n";
    Failed = true;
  };
  for (const std::string &Input : Inputs) {
    ErrorOr<std::unique_ptr<MemoryBuffer>> Buffer = MemoryBuffer::getFile(
        Input, /*IsText=*/false, /*RequiresNullTerminator=*/false);
    if (!Buffer)
      Fail("'" + Input + "': " + Buffer.getError().message());
    else if (Error E = readInput(**Buffer, C, IsMachO))
      Fail("'" + Input + "': " + toString(std::move(E)));
  }
  // A file that could not be read makes its symbols look undefined.
  if (!Failed) {
    C.check();
    for (const std::string &E : C.errors())
      Fail(E);
  }
  if (!Failed && Format == StampFormat::Args && IsMachO.value_or(false))
    Fail("--format=args is for ELF linkers, and the inputs are Mach-O");
  if (Failed)
    return 1;

  std::error_code EC;
  ToolOutputFile Out(Output, EC, sys::fs::OF_None);
  if (EC) {
    Fail("'" + Output + "': " + EC.message());
    return 1;
  }
  writeStamp(Out.os(), C.blocks(), IsMachO.value_or(false));
  Out.os().close();
  if (Out.os().has_error()) {
    Fail("'" + Output + "': " + Out.os().error().message());
    Out.os().clear_error();
    return 1;
  }
  Out.keep();
  return 0;
}
