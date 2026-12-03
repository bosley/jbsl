#include <iostream>
#include <string>
#include <vector>
#include <filesystem>

#include "compile.hpp"
#include "NablaExec.hpp"

namespace
{
    struct Args
    {
        std::string short_arg;
        std::string long_arg;
        std::string description;
    };

    std::vector<Args> JbslArguments;

    static const char * RUN_BYTECODE = ".__jbsl__run.out";
}

void show_help();

void show_version();

int runPath(std::string path);

// --------------------------------------------
// Entry
// --------------------------------------------

int main(int argc, char ** argv)
{
    JbslArguments = {

        { "-h", "--help",    "Display help message."},
        { "-v", "--version", "Display the version of Nabla." }
    };

    if(argc == 1)
    {
        show_help();
        return 0;
    }

    std::vector<std::string> args(argv, argv + argc);

    //  Help
    //
    if(args[1] == "-h" || args[1] == "--help")
    {
        show_help();
        return 0;
    }

    // Version info
    //
    if(args[1] == "-v" || args[1] == "--version")
    {
        show_version();
        return 0;
    }

    if(args[1] == "compile")
    {
        std::vector<std::string> compileArgs;
        compileArgs.push_back(args[0]);

        for(int i = 2; i < argc; i++)
        {
            compileArgs.push_back(args[i]);
        }

        return compileCommand(compileArgs);
    }

    if(args[1] == "run")
    {
        if(argc != 3)
        {
            std::cerr << "run expects a single path. Use -h for help" << std::endl;
            return 1;
        }

        return runPath(args[2]);
    }

    std::cerr << "Unknown command. Use -h for help" << std::endl;
    return 1;
}

// --------------------------------------------
// Show help
// --------------------------------------------

void show_help()
{
    std::cout << " ∇ JBSL ∇ | Help" << std::endl
              << "----------------------------------------------"
              << std::endl
              << "Short\tLong\t\tDescription" << std::endl
              << "----------------------------------------------"
              << std::endl;

    for(auto & a : JbslArguments)
    {
        std::cout << a.short_arg << "\t" << a.long_arg << "\t" << a.description << std::endl;
    }

    std::cout << "----------------------------------------------"
              << std::endl
              << "run <path>" << std::endl
              << "    .asm is assembled, then executed." << std::endl
              << "    A directory is assembled as a project, then executed." << std::endl
              << "    Any other path is executed as a binary." << std::endl
              << "compile [options]" << std::endl
              << "    Assemble an asm file or project. jbsl compile -h lists options."
              << std::endl;
}

// --------------------------------------------
// Show version
// --------------------------------------------

void show_version()
{
    std::cout << " ∇ Nabla ∇ | Version and build information"       << std::endl
              << "-------------------------------------------"      << std::endl
              << "Nabla Version  : " << NABLA_VERSION_INFO          << std::endl
              << "-------------------------------------------"      << std::endl;
    return;
}

// --------------------------------------------
//  Compile when the path requires it, then execute
// --------------------------------------------

int runPath(std::string path)
{
    std::filesystem::path asPath(path);
    bool compiled = false;

    if(asPath.extension() == ".asm")
    {
        if(assembleToFile(path, false, RUN_BYTECODE, false) != 0)
        {
            return 1;
        }

        compiled = true;
    }
    else if(std::filesystem::is_directory(std::filesystem::status(path)))
    {
        if(assembleToFile(path, true, RUN_BYTECODE, false) != 0)
        {
            return 1;
        }

        compiled = true;
    }

    std::string binary = compiled ? RUN_BYTECODE : path;

    APP::NablaExec exec;
    int result = exec.execFile(binary);

    if(compiled)
    {
        std::filesystem::remove(RUN_BYTECODE);
    }

    return result;
}
