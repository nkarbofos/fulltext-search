#include <iostream>
#include <string>
#include <vector>
#include <cctype>
#include <stdexcept>
#include <filesystem> 
#include <fstream> 
#include <algorithm>
#include <map>
#include <cmath>
#include <queue>

std::filesystem::path RestrictedDir;
std::fstream Barrel;
std::fstream FileIdBarrel;
std::fstream WordIdBarrel;

size_t FILES_NUM = 4;
size_t AVG_LEN = 0;
static const size_t TOP_SIZE = 10;
double K = 1;
double B = 0.5;

std::map<std::string, size_t> Hashmap_Word_Id;



enum TokenType {
    WORD,
    AND,
    OR,
    LPAREN,
    RPAREN,
    END
};

struct Token {
    TokenType type;
    std::string value;
};

class Tokenizer {
public:
    Tokenizer(const std::string& input) : input(input), pos(0) {}

    Token nextToken() {
        while(pos < input.length() && input[pos] == ' ') {
            ++pos;
        }
        if(pos >= input.length()) {
            return {END, ""};
        }

        if(isalpha(input[pos])) {
            size_t start = pos;
            while(pos < input.length() && (isalnum(input[pos]) || input[pos] == '_')) {
                ++pos;
            }
            std::string word = input.substr(start, pos - start);
            if (word == "AND") {
                return {AND, word};
            }
            if (word == "OR") {
                return {OR, word};
            }
            return {WORD, word};
        }

        char ch = input[pos++];
        switch(ch) {
            case '(':
                return {LPAREN, "("};
            case ')':
                return {RPAREN, ")"};
            default:
                throw std::runtime_error(std::string("Unexpected character: ") + ch);
        }
    }

private:
    std::string input;
    size_t pos;
};

struct Node {
    std::vector<size_t> files_id;
    virtual ~Node() = default;
};

struct WordNode : Node {
    std::string type = "word";
    std::string word;
    WordNode(const std::string& word) : word(word) {}
};

struct OperatorNode : Node {
    std::string type = "oper";
    TokenType op;
    Node* left;
    Node* right;

    OperatorNode(TokenType op, Node* left, Node* right) : op(op), left(left), right(right) {}
    ~OperatorNode() {
        delete left;
        delete right;
    }
};

class Parser {
public:
    Parser(Tokenizer& tokenizer) : tokenizer(tokenizer) {
        advance();
    }

    Node* parseExpression() {
        Node* node = parseTerm();
        while (currentToken.type == OR) {
            TokenType op = currentToken.type;
            advance();
            Node* right = parseTerm();
            node = new OperatorNode(op, node, right);
        }
        return node;
    }

private:
    Tokenizer& tokenizer;
    Token currentToken;

    void advance() {
        currentToken = tokenizer.nextToken();
    }

    Node* parseTerm() {
        Node* node = parseFactor();
        while (currentToken.type == AND) {
            TokenType op = currentToken.type;
            advance();
            Node* right = parseFactor();
            node = new OperatorNode(op, node, right);
        }
        return node;
    }

    Node* parseFactor() {
        if (currentToken.type == LPAREN) {
            advance();
            Node* node = parseExpression();
            if (currentToken.type != RPAREN) {
                throw std::runtime_error("Expected ')'");
            }
            advance();
            return node;
        } else if (currentToken.type == WORD) {
            Node* node = new WordNode(currentToken.value);
            advance();
            return node;
        } else {
            throw std::runtime_error("Expected word or '('");
        }
    }
};

void ProcessTree(Node* node, std::vector<std::string>& tasks, int indent = 0) {
    if (node == nullptr) {
        return;
    }
    if (auto wordNode = dynamic_cast<WordNode*>(node)) {
        std::transform(wordNode->word.begin(), wordNode->word.end(), wordNode->word.begin(), [](unsigned char c){ return std::tolower(c); });
        tasks.push_back(wordNode->word);
        if(Hashmap_Word_Id.find(wordNode->word) == Hashmap_Word_Id.end()) {
            return;
        }

        size_t word_id = Hashmap_Word_Id[wordNode->word];
        std::filesystem::path word_file_path = RestrictedDir / ("Words/" + std::to_string(word_id));
        std::fstream word_file(word_file_path);

        word_file.seekg(0, word_file.end);
        size_t files_num = word_file.tellg() / sizeof(size_t);
        word_file.seekg(0, word_file.beg);

        for(int w = 0; w < files_num; ++w) {
            size_t file_id;
            word_file.read((char*)(&file_id), sizeof(file_id));
            wordNode->files_id.push_back(file_id);
        }
    } else if (auto opNode = dynamic_cast<OperatorNode*>(node)) {
        ProcessTree(opNode->left, tasks, indent + 2);
        ProcessTree(opNode->right, tasks, indent + 2);
        if(opNode->op == AND) {
            std::set_intersection(opNode->left->files_id.begin(), opNode->left->files_id.end(), 
                    opNode->right->files_id.begin(), opNode->right->files_id.end(), std::back_inserter(opNode->files_id));
        } else {
            std::set_union(opNode->left->files_id.begin(), opNode->left->files_id.end(), 
                    opNode->right->files_id.begin(), opNode->right->files_id.end(), std::back_inserter(opNode->files_id));
        }
    }
}

void Parse(const std::string& input, std::vector<std::string>& tasks, std::vector<size_t>& f_id) {
    try {
        Tokenizer tokenizer(input);
        Parser parser(tokenizer);
        Node* root = parser.parseExpression();
        ProcessTree(root, tasks);
        f_id = root->files_id;
        delete root;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
    }
}



void GetStr(std::fstream& file, std::string& word)
{
    char symb = 0;
    while(true) {
        file.read(&symb, 1);
        if(symb == 0) {
            break;
        }
        word += symb;
    }
}

void SetHashmap()
{
    size_t id = 0;
    while(!WordIdBarrel.eof()) {
        std::string word = "";
        GetStr(WordIdBarrel, word);
        if(word == "") {
            break;
        }
        Hashmap_Word_Id[word] = id;
        ++id;
    }
    WordIdBarrel.seekg(0, WordIdBarrel.beg);
}

void GetFiles(const std::vector<std::string>& tasks, const std::vector<size_t>& files_id)
{
    FileIdBarrel.seekg( - sizeof(size_t), FileIdBarrel.end);
    FileIdBarrel.read((char*)(&AVG_LEN), sizeof(AVG_LEN));
    FileIdBarrel.seekg(0, FileIdBarrel.beg);


    std::map<size_t, double> files_inverted;
    for(size_t file_id : files_id) {
        FileIdBarrel.seekg(file_id, FileIdBarrel.beg);
        size_t file_place;
        size_t file_len;
        FileIdBarrel.read((char*)(&file_place), sizeof(file_place));
        FileIdBarrel.read((char*)(&file_len), sizeof(file_len));

        Barrel.seekg(file_place, Barrel.beg);
        std::string file_path;
        size_t file_dict_len;
        GetStr(Barrel, file_path);
        Barrel.read((char*)(&file_dict_len), sizeof(file_dict_len));

        size_t word_kolvo;
        for(int d = 0; d < file_dict_len; ++d) {
            size_t wid;
            Barrel.read((char*)(&wid), sizeof(wid));
            Barrel.read((char*)(&word_kolvo), sizeof(word_kolvo));

            for(int j = 0; j < tasks.size(); ++j) {
                if(wid == Hashmap_Word_Id[tasks[j]]) {
                    size_t word_id = Hashmap_Word_Id[tasks[j]];
                    std::filesystem::path word_file_path = RestrictedDir / ("Words/" + std::to_string(word_id));
                    std::fstream word_file(word_file_path);
                    
                    word_file.seekg(0, word_file.end);
                    size_t files_num = word_file.tellg() / sizeof(size_t);
                    word_file.close();

                    double p1 = (word_kolvo * (K + 1)) / (word_kolvo + K * (1 - B + B * ((double)(file_len) / AVG_LEN)));
                    double p2 = std::log2((FILES_NUM - files_num + 0.5) / (files_num + 0.5)) + 1;
                    double inverted_idx = p1 * p2;
                    files_inverted[file_place] += inverted_idx;
                }
            }
            Barrel.seekg(word_kolvo * sizeof(size_t), Barrel.cur);
        }
    }

    auto cmp = [](std::pair<size_t, double> a, std::pair<size_t, double> b) { return a.second > b.second; };
    std::priority_queue<std::pair<size_t, double>, std::vector<std::pair<size_t, double> >, decltype(cmp)> prior(cmp);
    for(auto inv : files_inverted) {
        prior.push(inv);
        if(prior.size() > TOP_SIZE) {
            prior.pop();
        }
    }
    std::vector<std::pair<size_t, double> > top_requests(files_inverted.size());
    for(int i = top_requests.size() - 1; i > -1; --i) {
        top_requests[i] = prior.top();
        prior.pop();
    }

    for(int i = 0; i < top_requests.size(); ++i) {
        Barrel.seekg(top_requests[i].first, Barrel.beg);
        std::string file_path;
        size_t file_dict_len;
        GetStr(Barrel, file_path);
        Barrel.read((char*)(&file_dict_len), sizeof(file_dict_len));

        std::cout << file_path << "\n";

        size_t word_kolvo = -1;
        for(int h = 0; h < file_dict_len; ++h) {
            size_t wid = -1;
            Barrel.read((char*)(&wid), sizeof(wid));
            Barrel.read((char*)(&word_kolvo), sizeof(word_kolvo));

            std::string word = "";
            for(int j = 0; j < tasks.size(); ++j) {
                if(wid == Hashmap_Word_Id[tasks[j]]) {
                    word = tasks[j];
                    break;
                }
            }
            if(word != "") {
                for(int j = 0; j < word_kolvo; ++j) {
                    size_t str_num;
                    Barrel.read((char*)(&str_num), sizeof(str_num));
                    std::cout << word << " " << str_num << "\n";
                }
            } else {
                Barrel.seekg(word_kolvo * sizeof(size_t), Barrel.cur);
            }
        }
    }
}


int main(int argc, char* argv[]) 
{
    std::filesystem::path path = "/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/TestDir";
    RestrictedDir = path / "Results";
    /*if (!exists(RestrictedDir)) { 
        create_directory(RestrictedDir);
    }
    if (!exists(RestrictedDir / "Words")) { 
        create_directory(RestrictedDir / "Words");
    }*/
    Barrel = std::fstream(RestrictedDir / "Barrel2");
    WordIdBarrel = std::fstream(RestrictedDir / "WordIdBarrel2");
    FileIdBarrel = std::fstream(RestrictedDir / "FileIdBarrel2");
    SetHashmap();

    std::string input = "";
    for(int i = 1; i < argc; ++i) {
        input += argv[i];
        if(i < argc - 1) {
            input += " ";
        }
    }

    std::vector<std::string> tasks;
    std::vector<size_t> files_id;
    Parse(input, tasks, files_id);
    GetFiles(tasks, files_id);
    
    Barrel.close();
    WordIdBarrel.close();
    FileIdBarrel.close();
}