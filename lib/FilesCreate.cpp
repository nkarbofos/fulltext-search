#include <filesystem> 
#include <fstream> 
#include <iostream>
#include <string>
#include <map>
#include <vector>
#include <sstream>

const char fill_symb = '!';

std::map<std::string, size_t> Hashmap_Word_Id;

std::filesystem::path RestrictedDir;
std::fstream Barrel;
std::fstream FileIdBarrel;
std::fstream WordIdBarrel;

void WriteBarrel(std::ifstream& file, const std::string& path, size_t file_len)
{
    size_t file_place = Barrel.tellp();
    size_t file_id = FileIdBarrel.tellp();
    FileIdBarrel.write((char*)(&file_place), sizeof(file_place));
    FileIdBarrel.write((char*)(&file_len), sizeof(file_len));

    std::map<size_t, std::vector<size_t> > Hashmap_Id_Cnt;
    size_t str_cnt = 1;
    while(!file.eof()) {
        std::string str;
        getline(file, str);

        int i = 0;
        while(i < str.size()) {
            std::string word = "";
            for(; i < str.size(); ++i) {
                if(!std::isalnum(str[i])) {
                    break;
                }
                word += str[i];
            }
            if(word == "") {
                continue;
            }

            if(Hashmap_Word_Id.find(word) == Hashmap_Word_Id.end()) {
                Hashmap_Word_Id[word] = Hashmap_Word_Id.size();
                WordIdBarrel.write(word.data(), word.size());
                WordIdBarrel.put(0);

                std::filesystem::path word_file_path = RestrictedDir / ("Words/" + std::to_string(Hashmap_Word_Id[word]));
                std::ofstream new_word_file(word_file_path);
                new_word_file.close();
            }
            Hashmap_Id_Cnt[Hashmap_Word_Id[word]].push_back(str_cnt);
        }
        ++str_cnt;
    }

    size_t temp = Hashmap_Id_Cnt.size();
    Barrel.write(path.data(), path.size());
    Barrel.put(0);
    Barrel.write((char*)(&temp), sizeof(temp));

    for(auto hash : Hashmap_Id_Cnt) {
        size_t word_id = hash.first;
        std::vector<size_t> word_pos = hash.second;
        temp = word_pos.size();
        Barrel.write((char*)(&word_id), sizeof(word_id));
        Barrel.write((char*)(&temp), sizeof(temp));
        Barrel.write((char*)(word_pos.data()), word_pos.size() * sizeof(size_t));

        std::filesystem::path word_file_path = RestrictedDir / ("Words/" + std::to_string(hash.first));
        std::ofstream word_file(word_file_path, std::ios::app);
        word_file.write((char*)(&file_id), sizeof(file_id));
        word_file.close();
    }
}

void GetFiles(std::filesystem::path parent_path, size_t& files_num, size_t& files_len) {
    for (const auto& entry : std::filesystem::directory_iterator(parent_path)) { 
        if(std::filesystem::is_directory(entry)) {
            if(entry.path() != RestrictedDir) {
                GetFiles(entry.path(), files_num, files_len);
            }
        } else {
            std::ifstream file(entry.path());
            if (file.is_open()) {
                file.seekg(0, file.end);
                size_t file_len = file.tellg();
                file.seekg(0, file.beg);

                WriteBarrel(file, entry.path(), file_len);
                ++files_num;
                files_len += file_len;
                file.close();
            } 
            else { 
                std::cerr << "Failed to open file: " << entry.path() << "\n";
            }
        }
    }
}

void ProcessAllFiles(std::filesystem::path parent_path)
{   
    size_t files_num = 0;
    size_t files_len = 0;
    GetFiles(parent_path, files_num, files_len);

    size_t avg = files_len / files_num;
    FileIdBarrel.write((char*)(&avg), sizeof(avg));
}

int main() 
{
    std::filesystem::path path = "/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/TestDir";
    RestrictedDir = path / "Results";
    if (!exists(RestrictedDir)) { 
        create_directory(RestrictedDir);
    }
    if (!exists(RestrictedDir / "Words")) { 
        create_directory(RestrictedDir / "Words");
    }
    std::ofstream oBarrel = std::ofstream(RestrictedDir / "Barrel2");
    std::ofstream oWordIdBarrel = std::ofstream(RestrictedDir / "WordIdBarrel2");
    std::ofstream oFileIdBarrel = std::ofstream(RestrictedDir / "FileIdBarrel2");
    oBarrel.close();
    oWordIdBarrel.close();
    oFileIdBarrel.close();

    Barrel = std::fstream(RestrictedDir / "Barrel2", std::ios::in | std::ios::out | std::ios::binary);
    WordIdBarrel = std::fstream(RestrictedDir / "WordIdBarrel2", std::ios::in | std::ios::out | std::ios::binary);
    FileIdBarrel = std::fstream(RestrictedDir / "FileIdBarrel2", std::ios::in | std::ios::out | std::ios::binary);

    ProcessAllFiles(path);

    Barrel.close();
    WordIdBarrel.close();
    FileIdBarrel.close();
}
