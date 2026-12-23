#pragma once
#include <initializer_list>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <queue>
#include <filesystem>
#include <fstream>
#include <iostream>

#ifdef _WIN32
#define WIN 1
#include <windows.h>
#else
#define WIN 0
#endif

#define AUTO_REBUILD(argc,argv) {ombd::_rebuild(__FILE__,argc,argv);}
#define START {ombd::quick_start(__FILE__);}

namespace ombd {
    namespace fs=std::filesystem;
    struct option{
        std::string data;
        option(const char* str):data(str){}
        option(const std::string& str):data(str){}
        option(const fs::path& path):data(path.string()){}
    };
    inline void info(std::initializer_list<option> options){
        for(const auto& i:options){std::cout<<i.data;}
        std::cout<<std::endl;
    }
    #ifdef LOG_INFO
        inline void om_log(std::initializer_list<option> options){info(options);}
    #else
        inline void om_log(std::initializer_list<option> options){}
    #endif
    inline void cmd(std::initializer_list<option> options,bool cmd_info=1){
        #ifdef _WIN32
            std::string m_cmd{};
            for(const auto& i:options){m_cmd+=i.data+" ";}
            if(cmd_info){info({"[CMD]: ",m_cmd});}
            system(m_cmd.c_str());
        #else
            static_assert(0, "TODO");
        #endif
    }
    inline void cmd(const std::vector<option>& options,bool cmd_info=1){
        #ifdef _WIN32
            std::string m_cmd{};
            for(const auto& i:options){m_cmd+=i.data+" ";}
            if(cmd_info){info({"[CMD]: ",m_cmd});}
            system(m_cmd.c_str());
        #else
            static_assert(0, "TODO");
        #endif
    }
    inline bool later(const fs::path& file1,const fs::path& file2){return fs::last_write_time(file1)>fs::last_write_time(file2);}
    inline void _rebuild(const char* file,int argc,char* argv[]){
    if(later(argv[0],file)){return;}
        fs::rename(argv[0],fs::path(argv[0]).parent_path()/"old_ombd.exe");
        cmd({   "g++",
                fs::path(file),
                "-o",
                fs::path(argv[0]),
                "-std=c++17"
        });
        info({"already self rebuild"});
        cmd({argv[0]},0);
        exit(0);
    }
    inline void quick_start(const char* file){
        fs::path new_path{fs::path(file).parent_path()/"ombd.cpp"};
        fs::rename(file, new_path);
        std::ofstream of(new_path);
        of<<"//#define LOG_INFO\n"
            "#include \"oh_my_build.hpp\"\n"
            "int main(int argc,char* argv[]){\n"
            "\tAUTO_REBUILD(argc,argv);\n"
            "\tusing namespace ombd;\n"
            "\tinfo({\"oh my build!\"});\n"
            "\n"
            "}\n";
        of.close();
        cmd({   "g++",
                new_path,
                "-o",
                fs::path(file).parent_path()/"ombd.exe",
                "-std=c++17"
        });
    }
    namespace Task{
        static std::unordered_map<fs::path,std::unordered_set<fs::path>> dependency;
        inline void depend(fs::path target,std::initializer_list<fs::path> depends){
            auto findstar=[](const std::string& s)->bool{
                for(const auto& i:s){if(i=='*'){return 1;}}
                return 0;
            };
            auto matchstar=[](const std::string& star,const std::string& s)->bool{
                int i{0};
                if(star.size()>(s.size()+1)){return 0;}
                while(i<star.size()&&star[i]!='*'){++i;}
                if(star.substr(0,i)!=s.substr(0,i)){return 0;}
                if(star.substr(i+1)!=s.substr(s.size()-star.size()+i+1)){return 0;}
                return 1;
            };
            for(const auto& i:depends){
                if(!findstar(i.filename().string())){
                    dependency[target].insert(i);
                    continue;
                }
                for(const auto& j:fs::directory_iterator(i.parent_path())){
                    if(matchstar(i.filename().string(), j.path().filename().string())){
                        dependency[target].insert(j.path());
                    }
                }
            }
        }
        inline void depend(std::initializer_list<std::pair<fs::path,std::initializer_list<fs::path>>> depends){
            for(auto& i:depends){depend(i.first,i.second);}
        }
        static std::unordered_map<fs::path,std::vector<option>> command;
        static fs::path work_space;
        static fs::path main;
        inline std::vector<option> auto_cmd(fs::path from,std::string name="",fs::path to="src/build"){
            if(name.empty()){name=from.stem().string();}
            if(from.extension()==".cpp"){return {"g++","-c",work_space/from,"-o",work_space/to/(name+".o")};}
            if(from.extension()==".o"){return {"g++",work_space/from,"-o",work_space/to/(name+".exe")};}
            return {};
        }
        inline void auto_cpp_to_o(const fs::path& target,const fs::path& range=""){
            for(const auto& i:fs::recursive_directory_iterator(work_space/range)){
                if(i.path().extension()==".cpp"&&i.path().stem()!="ombd"){
                    fs::path to{target/(i.path().stem().string()+".o")};
                    fs::path cut{fs::relative(i.path(),work_space)};
                    depend(to,{cut});
                    command[to]=auto_cmd(cut,"",target);
                }
            }
        }
        inline void run_cmd(const fs::path& target){
            if(!command[target].size()){return;}
            cmd(command[target]);
        }
        inline bool _depend_check_head(const fs::path& target){
            //info({"    target:",target," ",std::to_string(fs::last_write_time(target).time_since_epoch().count())});
            std::unordered_set<fs::path> checked;
            std::queue<fs::path> now;
            bool need{0};
            for(const auto& i:dependency[target]){now.push(i);}
            while(!now.empty()){
                if(!fs::exists(now.front())){
                    info({"error: ",now.front()," don't exist, depended by ",target});
                    exit(1);
                }
                if(!checked.insert(target).second){now.pop();continue;}
                //info({"    compare:",now.front()," ",std::to_string(fs::last_write_time(now.front()).time_since_epoch().count())});
                if(later(now.front(), target)){need=1;break;}
                for(const auto& i:dependency[now.front()]){now.push(i);}
                now.pop();
            }
            return need;
        }
        inline bool _depend_check(const fs::path& target,const fs::path& last="",bool entrance=1){
            static std::unordered_set<fs::path> checked;
            bool need{!fs::exists(target)};
            om_log({target,"  \t exist:  \t",std::to_string(!need)});
            if(entrance){checked.clear();}
            else{if((!need)&&fs::exists(last)){need=later(target, last);}}
            if(!checked.insert(target).second){
                info({"only head-file can depend each other"});
                exit(1);
            }
            for(const auto& i:dependency[target]){
                if(i.extension()==".cpp"){
                    if(!need){need|=_depend_check_head(target);}
                }
                else{need|=_depend_check(i,target,0);}
            }
            om_log({target,"  \t need:   \t",std::to_string(need)});
            if(need){run_cmd(target);}
            return need;
        }
        inline void run(fs::path target=main){
            if(target==main){for(const auto& i:dependency){if(i.first.extension()==".o"){_depend_check(i.first);}}}
            _depend_check(target);
        }
    };
}
