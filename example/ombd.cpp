//#define LOG_INFO
//#define NO_COLOR
#include "oh_my_build.hpp"

int main(int argc,char* argv[]){
    AUTO_REBUILD(argc,argv);
    using namespace ombd;
    Task::work_space=fs::path(argv[0]).parent_path();
    fs::path bd="src/build";
    Task::auto_cpp_to_o(bd);
    Task::depend({
        {"output/main" _EX,{bd/"*.o"}},
        {"src/main.cpp",{"src/hello.hpp"}},
        {"src/hello.cpp",{"src/hello.hpp"}}
    });
    Task::command["output/main" _EX]=Task::auto_cmd(bd/"*.o","main","output");
    Task::main="output/main" _EX;
    Task::run();
    info({"oh my build!"},green);//
    cmd({(Task::work_space/"output/main" _EX)});
}
