// Test driver for the argparse port: builds a parser that uses most of the
// public API, parses argv, and prints what it got. The same file builds
// against upstream argparse.hpp, which gives the expected output; the few
// places where the port's API differs test ARGPARSE_SAFE_CXX_PORT.
#include "argparse.hpp"

#include <cstdio>
#include <string>
#include <vector>

// Upstream's header does not define __unsafe.
#ifndef __unsafe
#define __unsafe
#endif

// Safe C++ bans the global std::cout, so the driver prints with printf.
static void print_line(const std::string &line) {
  std::printf("%s\n", line.c_str());
}

static void print_list(const std::string &name,
                       const std::vector<std::string> &values) {
  std::string line = name + ":";
  for (const auto &v : values)
    line += " " + v;
  print_line(line);
}

static std::string flag(bool b) { return b ? "1" : "0"; }

static int run(const std::vector<std::string> &args) {
  argparse::ArgumentParser program("prog", "1.2.3");
  program.add_description("Driver for the argparse port.");
  program.add_epilog("See the port notes for details.");

  program.add_argument("input").help("input file");
  program.add_argument("-n", "--count")
      .help("how many")
      .default_value(3)
      .scan<'i', int>();
  program.add_argument("-v", "--verbose").help("talk more").flag();
  program.add_argument("--ratio").default_value(0.5).scan<'g', double>();
  program.add_argument("--hex").scan<'x', unsigned>();
  program.add_argument("--files")
      .help("one or more files")
      .nargs(argparse::nargs_pattern::at_least_one);
  program.add_argument("--pair").nargs(2).scan<'i', int>();
  program.add_argument("--mode")
      .choices("fast", "slow")
      .default_value("fast");
  program.add_argument("-I").help("include dir").append();
  // An action with a bound argument.
  program.add_argument("--offset").action(
      [](int base, const std::string &s) { return base + std::stoi(s); }, 100);
#ifdef ARGPARSE_SAFE_CXX_PORT
  // store_into is gone from the port; read the value after parsing.
  program.add_argument("--level").help("a level").scan<'d', int>();
  // The group is a view returned by value.
  auto group = program.add_mutually_exclusive_group();
#else
  int level = 0;
  program.add_argument("--level").help("a level").store_into(level);
  auto &group = program.add_mutually_exclusive_group();
#endif
  group.add_argument("--first");
  group.add_argument("--second");
  program.at("--first").flag();
  program.at("--second").flag();

  argparse::ArgumentParser add_cmd("add");
  add_cmd.add_description("Add files to the index");
  add_cmd.add_argument("paths").remaining();

  argparse::ArgumentParser commit_cmd("commit");
  commit_cmd.add_description("Record changes");
  commit_cmd.add_argument("-m", "--message").required();
  commit_cmd.add_argument("--amend").flag();

  program.add_subparser(add_cmd);
  program.add_subparser(commit_cmd);

  try {
    program.parse_args(args);
  } catch (const std::exception &err) {
    print_line(std::string("error: ") + err.what());
    std::printf("%s", program.help().str().c_str());
    return 1;
  }

#ifdef ARGPARSE_SAFE_CXX_PORT
  const int level = program.present<int>("--level").value_or(0);
#endif

  print_line("input: " + program.get<std::string>("input"));
  print_line("count: " + std::to_string(program.get<int>("--count")));
  print_line("verbose: " + flag(program.get<bool>("--verbose")));
  // %g, as the default ostream formatting of a double.
  std::printf("ratio: %g\n", program.get<double>("--ratio"));
  if (auto hex = program.present<unsigned>("--hex"))
    print_line("hex: " + std::to_string(*hex));
  if (auto files = program.present<std::vector<std::string>>("--files"))
    print_list("files", *files);
  if (program.is_used("--pair")) {
    auto pair = program.get<std::vector<int>>("--pair");
    print_line("pair: " + std::to_string(pair.at(0)) + " " +
               std::to_string(pair.at(1)));
  }
  print_line("mode: " + program.get<std::string>("--mode"));
  if (auto inc = program.present<std::vector<std::string>>("-I"))
    print_list("I", *inc);
  print_line("level: " + std::to_string(level));
  if (auto offset = program.present<int>("--offset"))
    print_line("offset: " + std::to_string(*offset));
  print_line("first: " + flag(program.get<bool>("--first")) +
             " second: " + flag(program.get<bool>("--second")));
  // The port's parent parser owns copies of its subparsers; at() reads them
  // in both versions.
  if (program.is_subcommand_used("add")) {
    print_list("add paths", program.at<argparse::ArgumentParser>("add")
                                .get<std::vector<std::string>>("paths"));
  } else if (program.is_subcommand_used(commit_cmd)) {
    const auto &commit = program.at<argparse::ArgumentParser>("commit");
    print_line("commit message: " + commit.get<std::string>("-m") +
               " amend: " + flag(commit.get<bool>("--amend")));
  }
  print_line("usage line: " + program.usage());
  return 0;
}

// The rest of the API, on a fixed command line: parent parsers, prefix
// chars, the other scan shapes, integer choices, metavar, hidden arguments,
// aliases, groups, multi-line help, and parse_known_args.
static int run_extra() {
  argparse::ArgumentParser parent("parent", "1.0",
                                  argparse::default_arguments::help);
  parent.add_argument("--verbose").flag();

  argparse::ArgumentParser p("extra", "2.0", argparse::default_arguments::none);
  p.add_parents(parent);
  p.set_prefix_chars("-+");
  p.add_argument("+x").scan<'d', unsigned char>();
  p.add_argument("--bits").scan<'b', unsigned>();
  p.add_argument("--oct").scan<'o', unsigned long>();
  p.add_argument("--sci").scan<'e', float>();
  p.add_argument("--fix").scan<'f', double>();
  p.add_argument("--hexf").scan<'a', double>();
  p.add_argument("--level").choices(1, 2, 3).scan<'i', int>();
  p.add_argument("--names")
      .nargs(1, 3)
      .metavar("NAME")
      .default_value(std::vector<std::string>{"x"});
  p.add_argument("--secret").hidden();
  p.add_argument("--long")
      .implicit_value(42)
      .default_value(0)
      .help("line one\nline two");
#ifdef ARGPARSE_SAFE_CXX_PORT
  // Named, since an Argument of p passed to p overlaps it.
  p.add_hidden_alias_for("--long", "--lng");
#else
  p.add_hidden_alias_for(p.at("--long"), "--lng");
#endif
  p.add_group("Extra group");
  p.add_argument("--grouped").flag();
  p.set_usage_max_line_width(50);

  const std::vector<std::string> args = {
      "extra", "+x",    "200",   "--bits", "0b101", "--oct",   "017",
      "--sci", "1.5e3", "--fix", "2.75",   "--hexf", "0x1p4",  "--level",
      "2",     "--names", "a",   "b",      "--lng", "--verbose", "--what",
      "pos"};
  const auto unknown = p.parse_known_args(args);
  print_list("unknown", unknown);
  print_line("x: " + std::to_string(int(p.get<unsigned char>("+x"))));
  print_line("bits: " + std::to_string(p.get<unsigned>("--bits")));
  print_line("oct: " + std::to_string(p.get<unsigned long>("--oct")));
  std::printf("sci: %g fix: %g hexf: %g\n", double(p.get<float>("--sci")),
              p.get<double>("--fix"), p.get<double>("--hexf"));
  print_line("level: " + std::to_string(p.get<int>("--level")));
  print_list("names", p.get<std::vector<std::string>>("--names"));
  print_line("long: " + std::to_string(p.get<int>("--long")));
  print_line("verbose: " + flag(p.get<bool>("--verbose")));
  print_line("fix == 2.75: " + flag(p["--fix"] == 2.75));
  print_line("parsed: " + flag(static_cast<bool>(p)));
  std::printf("%s", p.help().str().c_str());
  return 0;
}

int main(int argc, char *argv[]) {
  std::vector<std::string> args;
  for (int i = 0; i < argc; ++i)
    args.push_back(argv[i]);
  if (args.size() == 2 && args.at(1) == "extra")
    return run_extra();
  return run(args);
}
