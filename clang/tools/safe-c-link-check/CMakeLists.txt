set(LLVM_LINK_COMPONENTS
  BinaryFormat
  Object
  Support
  )

add_clang_tool(safe-c-link-check
  SafeCLinkCheck.cpp
  )
