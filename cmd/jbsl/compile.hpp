#ifndef JBSL_COMPILE_HPP
#define JBSL_COMPILE_HPP

#include <string>
#include <vector>

// ------------------------------------------------------------
//  Parse Solace options and assemble. args[0] is the program name.
// ------------------------------------------------------------

int compileCommand(const std::vector<std::string>& args);

// ------------------------------------------------------------
//  Assemble one asm file, or a project directory, to an output file.
// ------------------------------------------------------------

int assembleToFile(const std::string& input, bool isProject, const std::string& output, bool verbose);

#endif
