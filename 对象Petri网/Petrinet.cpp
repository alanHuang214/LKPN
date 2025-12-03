#pragma once
#include <memory>
#include <stdexcept>
#include "rapidjson/document.h"
#include "rapidjson/filereadstream.h"
#include "PetriNet.h"




namespace fs = filesystem;

using namespace std;

/*获取相邻房间信息*/
unordered_map<string, vector<int>> get_adjoining_info(int row, int column, const vector<int>& excluded_rooms) {
    unordered_map<string, vector<int>> result;
    unordered_set<int> excluded(excluded_rooms.begin(), excluded_rooms.end());

    for (int r = 1; r <= row; r++) {
        for (int c = 1; c <= column; c++) {
            int room = (r - 1) * column + c;
            if (excluded.count(room)) continue;

            vector<int> neighbors = { room }; // 包含自身

            // 检查四个方向
            if (r > 1) { // 上
                int up = room - column;
                if (!excluded.count(up)) neighbors.push_back(up);
            }
            if (r < row) { // 下
                int down = room + column;
                if (!excluded.count(down)) neighbors.push_back(down);
            }
            if (c > 1) { // 左
                int left = room - 1;
                if (!excluded.count(left)) neighbors.push_back(left);
            }
            if (c < column) { // 右
                int right = room + 1;
                if (!excluded.count(right)) neighbors.push_back(right);
            }

            result[to_string(room)] = neighbors;
        }
    }

    // 打印结果
    for (const auto& pair : result) {
        cout << "Room " << pair.first << ": ";
        for (int room : pair.second) {
            cout << room << " ";
        }
        cout << endl;
    }
    return result;
}

/*获取根节点的“符号-隶属变迁”映射关系*/
unordered_map<string, vector<string>> get_root_symbol(unordered_map<string, vector<int>> adjoining_info) {
    unordered_map<string, vector<string>>root_symbol;
    // 1. 填充unordered_map：同一个Key的元素追加到同一个vector中
    for (const auto& pair : adjoining_info) {
        const string key = "X" + pair.first + ",0"; // 构造Key（如X2,0）
        // 追加第一个元素：t_X2
        root_symbol[key].push_back("t_X" + pair.first);
        // 追加第二个元素：t_X2_
        root_symbol[key].push_back("t_X" + pair.first + "_");
    }

    // 2. 打印unordered_map的完整信息（验证Key对应多元素vector）
    cout << "\n===== root_symbol 详细信息 =====" << endl;
    for (const auto& um_pair : root_symbol) {
        cout << "Key: " << um_pair.first << " | Value: [";
        const auto& vec = um_pair.second;
        for (size_t i = 0; i < vec.size(); ++i) {
            cout << vec[i];
            if (i != vec.size() - 1) {
                cout << ", ";
            }
        }
        cout << "]" << endl;
    }
    //// 3. 示例：根据Key（如X2,0）查询对应的vector
    //cout << "\n===== 按Key查询示例 =====" << endl;
    //string target_key = "X2,0";
    //auto it = root_symbol.find(target_key);
    //if (it != root_symbol.end()) {
    //    cout << "查询Key \"" << target_key << "\" 结果：[";
    //    for (size_t i = 0; i < it->second.size(); ++i) {
    //        cout << it->second[i];
    //        if (i != it->second.size() - 1) {
    //            cout << ", ";
    //        }
    //    }
    //    cout << "]" << endl;
    //}
    //else {
    //    cout << "Key \"" << target_key << "\" 不存在！" << endl;
    //}
    return root_symbol;
};

/*获取1时刻节点的“符号-隶属变迁”映射关系*/
unordered_map<string, vector<string>> get_symbol(
    const unordered_map<string, vector<int>>& adjoining_info,
    int column  // 列数，用于推导南北方向（S/N）
) {
    unordered_map<string, vector<string>> symbol;

    // 遍历邻接信息的每个键值对（key=房间号字符串，value=相邻房间列表）
    for (const auto& adj_pair : adjoining_info) {
        // 1. 提取当前房间号（string转int）
        const string& current_room_str = adj_pair.first;
        int current_room;
        try {
            current_room = stoi(current_room_str); // 字符串转数字，处理异常
        }
        catch (const invalid_argument& e) {
            cerr << "错误：房间号 " << current_room_str << " 不是有效数字！" << endl;
            continue;
        }
        catch (const out_of_range& e) {
            cerr << "错误：房间号 " << current_room_str << " 超出整数范围！" << endl;
            continue;
        }

        // 2. 初始化方向列表（默认包含F），但先存原始方向，后续拼接
        vector<string> raw_directions = { "F" };

        // 3. 遍历当前房间的所有相邻房间，推导方向
        const vector<int>& adjacent_rooms = adj_pair.second;
        for (int adjacent_room : adjacent_rooms) {
            if (adjacent_room == current_room - 1) {
                // 西（W）：当前房间号-1
                raw_directions.push_back("W");
            }
            else if (adjacent_room == current_room + 1) {
                // 东（E）：当前房间号+1
                raw_directions.push_back("E");
            }
            else if (adjacent_room == current_room - column) {
                // 南（S）：当前房间号 - 列数
                raw_directions.push_back("S");
            }
            else if (adjacent_room == current_room + column) {
                // 北（N）：当前房间号 + 列数
                raw_directions.push_back("N");
            }
            else if (adjacent_room == current_room) {
                // 停留（P）：相邻房间=当前房间
                raw_directions.push_back("P");
            }
            // 无匹配条件则不添加方向
        }

        // 4. 核心调整：拼接目标Value（t_X{房间号}{方向}）+ 调整Key格式
        vector<string> target_directions; // 存储拼接后的方向字符串
        for (const string& dir : raw_directions) {
            // 拼接规则：t_X + 房间号 + 方向（如 t_X2F、t_X2P）
            string target_str1 = "t_X" + current_room_str + dir + ",1";
            string target_str0 = "t_X" + current_room_str + dir + ",1_";
            target_directions.push_back(target_str1);
            target_directions.push_back(target_str0);
        }
        // 调整Key格式：X{房间号},1（如 X2,1）
        string target_key = "X" + current_room_str + ",1";
        // 将拼接后的结果存入symbol
        symbol[target_key] = target_directions;

    }

    // 打印调整后的结果（验证格式）
    cout << "===== 调整后房间方向列表 =====" << endl;
    for (const auto& pair : symbol) {
        cout << "Key: " << pair.first << " | Value: [";
        const auto& dirs = pair.second;
        for (size_t i = 0; i < dirs.size(); ++i) {
            cout << dirs[i];
            if (i != dirs.size() - 1) {
                cout << ", ";
            }
        }
        cout << "]" << endl;
    }
    return symbol;
}

/*获取测量节点的“符号-隶属变迁”映射关系*/
unordered_map<string, vector<string>> get_measure(
    const unordered_map<string, vector<int>>& adjoining_info
) {
    unordered_map<string, vector<string>> measure;
    // 定义四个方向（E/S/W/N）
    const vector<string> Measure = { "E", "S", "W", "N" };

    // 第一层循环：遍历四个方向
    for (const string& dir : Measure) {
        // 第二层循环：遍历adjoining_info的所有key（房间号字符串）
        for (const auto& adj_pair : adjoining_info) {
            const string& room_str = adj_pair.first; // 房间号（如"2"、"3"）

            // 拼接目标字符串：方向 + 房间号（如"E2"、"S3"）
            string target_str = dir + room_str;

            // 追加到对应方向的vector中（支持多个元素，此处示例追加2个，可按需调整）
            measure[dir].push_back("t_" + target_str);          // 如 "E2"
            measure[dir].push_back("t_" + target_str + "_");    // 如 "E2_"（可选，按需求保留/删除）
        }
    }

    // 打印验证：输出measure的完整内容
    cout << "\n===== measure 详细信息 =====" << endl;
    for (const auto& um_pair : measure) {
        cout << "Key: " << um_pair.first << " | Value: [";
        const auto& vec = um_pair.second;
        for (size_t i = 0; i < vec.size(); ++i) {
            cout << vec[i];
            if (i != vec.size() - 1) {
                cout << ", ";
            }
        }
        cout << "]" << endl;
    }

    return measure;
}


vector<string> get_symbolSequence(int row, int column, const vector<int>& excluded_rooms) {
    vector<string> symbolSequence;
    unordered_set<int> excluded(excluded_rooms.begin(), excluded_rooms.end());
    /*添加初始层*/
    for (int r = 1; r <= row; r++) {
        for (int c = 1; c <= column; c++) {
            int room = (r - 1) * column + c;
            if (excluded.count(room)) continue;
            string room_str = to_string(room);  // int转string
            string symbol = "X" + room_str + ",0"; // 拼接成 "X{room},0"
            symbolSequence.push_back(symbol);// 添加到vector
        }
    }
    /*添加转移层*/
    for (int r = 1; r <= row; r++) {
        for (int c = 1; c <= column; c++) {
            int room = (r - 1) * column + c;
            if (excluded.count(room)) continue;
            string room_str = to_string(room);  // int转string
            string symbol = "X" + room_str + ",1"; // 拼接成 "X{room},1"
            symbolSequence.push_back(symbol);// 添加到vector
        }
    }
    /*添加测量层*/
    symbolSequence.push_back("E");
    symbolSequence.push_back("S");
    symbolSequence.push_back("W");
    symbolSequence.push_back("N");

    return symbolSequence;
}

/* Transition */
// 获取变迁名称
string Transition::get_name() const {
    return trans_name_;
}

vector<string> Transition::get_pre_arcs() const {
    return pre_arcs_;
}

vector<string> Transition::get_post_arcs() const {
    return post_arcs_;
}

/* Place */
/* 构造函数 */
Place::Place(const string& name, int8_t token, double prob,
        const vector<string>& pre_arcs,
    const vector<string>& post_arcs) :
        place_name_(name),
        token_(token),
        probability_(prob),
        pre_arcs_(pre_arcs),
        post_arcs_(post_arcs) {
    }

// 非概率库所
Place::Place(const string& name, int8_t token,
    const vector<string>& pre_arcs,
    const vector<string>& post_arcs) :
    place_name_(name),
    token_(token),
    pre_arcs_(pre_arcs),
    post_arcs_(post_arcs) {
}

/*token相关操作*/
void Place::set_token(int8_t token) {
        token_ = token;
    }

void Place::add_token(int8_t token) {
        token_ += token;
    }

void Place::del_token(int8_t token) {
        if (token_ >= token) {
            token_ -= token;
        }
        else {
            cout << "库所名" << this->place_name_ << endl;
            cout << "库所token" << this->token_ << endl;
            throw runtime_error("Insufficient tokens to delete");
        }
    }

/*获取信息的相关操作*/
string Place::get_name() const {
    return place_name_;
}

int8_t Place::get_token() const {
    return token_;
}

vector<string> Place::get_pre_arcs() const {
    return pre_arcs_;
}

vector<string> Place::get_post_arcs() const {
    return post_arcs_;
}

double Place::get_probability() const {
    return probability_;
}

/*设置信息的相关操作*/
void Place::set_pre_arcs(const vector<string>& pre_arcs) {
    pre_arcs_ = pre_arcs;
}

void Place::set_post_arcs(const vector<string>& post_arcs) {
    post_arcs_ = post_arcs;
}

void Place::set_probability(double prob) {
        probability_ = prob;
    }



/* Node */
//构造函数
/* Marking 为string */
//Node::Node(unsigned int id,
//    vector<Place> state,
//    bool is_open,
//    vector<tuple<unsigned int, string, weakPtrNode>> fathers,
//    bool is_leaf,
//    double node_prob)
//    : id_(id),
//    state_(move(state)),
//    is_open_(is_open),
//    fathers_(move(fathers)), // 移动构造，高效
//    is_leaf_(is_leaf),
//    node_prob_(node_prob)
//{
//}


// 构造函数1：weakPtrNode版本
Node::Node(unsigned long id,
    vector<Place> state,
    bool is_open,
    vector<tuple<unsigned long, string, unsigned long>> fathers,
    bool is_leaf,
    double node_prob)
    : id_(id),
    state_(move(state)),
    is_open_(is_open),
    fathers_(move(fathers)),
    is_leaf_(is_leaf),
    node_prob_(node_prob)
{
}



/* Marking 为vector<int> */
//Node::Node(unsigned int& id_, vector<int> marking_,bool& is_open_,
//    vector<tuple<unsigned int, string, ptrNode >>& fathers,
//    bool& is_leaf_,double& node_prob;) :
//    id_(id_),
//    marking_(marking_),
//    is_open_(is_open_),
//    fathers(fathers_),
//    is_leaf_(is_leaf_),
//    node_prob_(node_prob_){
//}
//

///* 判断节点是否相同（标识相等） */
//bool Node::operator==(const Node& n) const {
//    if (n.marking_.size() != this->marking_.size())
//        return false;
//    for (int i = 0; i < n.marking_.size(); ++i) {
//        if (n.marking_[i] != this->marking_[i])
//            return false;
//    }
//    return true;
//}










/* PetriNet */
void PetriNet::buildCacheStructures() {
        // 清空现有缓存
        place_names.clear();
        place_index.clear();
        transition_index.clear();

        // 构建place索引
        size_t index = 0;
        for (const auto& [name, place] : places) {
            place_names.push_back(name);
            place_index[name] = index++;
        }

        // 构建transition索引
        index = 0;
        for (const auto& [name, transition] : transitions) {
            transition_index[name] = index++;
        }

        cache_built = true;

        cout << "Place数量: " << place_names.size() << endl;
        cout << "Transition数量: " << transition_index.size() << endl;
    }

void PetriNet::parseArcsWithWeights(const rapidjson::Value& arcs,vector<string>& arc_list,
    unordered_map<string, int>& weight_map) {
    if (arcs.IsObject()) {
        for (auto it = arcs.MemberBegin(); it != arcs.MemberEnd(); ++it) {
            string arc_name = it->name.GetString();
            int weight = it->value.GetInt();

            // 添加到名称列表
            arc_list.push_back(arc_name);
            // 添加到权重映射
            weight_map[arc_name] = weight;
        }
    }
}

PetriNet::PetriNet(const string& json_path) {
    if (!json_path.empty() && fs::exists(json_path)) {
        // 使用安全的 fopen_s
        FILE* fp = nullptr;
        errno_t err = fopen_s(&fp, json_path.c_str(), "rb");
        if (err != 0 || !fp) {
            cerr << "无法打开文件: " << json_path << " (错误代码: " << err << ")" << endl;
            return;
        }

        char readBuffer[65536];
        rapidjson::FileReadStream is(fp, readBuffer, sizeof(readBuffer));
        rapidjson::Document doc;
        doc.ParseStream(is);
        fclose(fp);

        if (doc.HasParseError()) {
            cerr << "JSON解析错误 (offset " << doc.GetErrorOffset()
                << "): " << doc.GetParseError() << endl;
            return;
        }

        if (!doc.IsObject()) {
            cerr << "JSON根元素不是对象" << endl;
            return;
        }

        // 解析 places
        if (doc.HasMember("places") && doc["places"].IsObject()) {
            const auto& places_obj = doc["places"];
            for (auto it = places_obj.MemberBegin(); it != places_obj.MemberEnd(); ++it) {
                string place_name = it->name.GetString();
                const auto& place_info = it->value;

                if (!place_info.IsObject()) {
                    cerr << "Place " << place_name << " 的信息不是对象" << endl;
                    continue;
                }

                // 检查必需字段
                if (!place_info.HasMember("token_num") || !place_info["token_num"].IsInt() ||
                    !place_info.HasMember("pre_arcs") || !place_info["pre_arcs"].IsObject() ||
                    !place_info.HasMember("post_arcs") || !place_info["post_arcs"].IsObject()) {
                    cerr << "Place " << place_name << " 缺少必需字段或字段类型错误" << endl;
                    continue;
                }

                int token_num = place_info["token_num"].GetInt();

                vector<string> pre_arcs;
                vector<string> post_arcs;
                unordered_map<string, int> pre_arcs_weights;
                unordered_map<string, int> post_arcs_weights;

                // 解析Place的弧（变迁名称和权重）
                parseArcsWithWeights(place_info["pre_arcs"], pre_arcs, pre_arcs_weights);
                parseArcsWithWeights(place_info["post_arcs"], post_arcs, post_arcs_weights);

                // 创建Place对象 - 检查是否有probability字段
                if (place_info.HasMember("probability") && place_info["probability"].IsNumber()) {
                    double probability = place_info["probability"].GetDouble();
                    places[place_name] = make_shared<Place>(place_name, token_num, probability, pre_arcs, post_arcs);
                    // 设置权重信息
                    places[place_name]->set_pre_arcs_weights(pre_arcs_weights);
                    places[place_name]->set_post_arcs_weights(post_arcs_weights);
                }
                else {
                    //places[place_name] = make_shared<Place>(place_name, token_num, pre_arcs, post_arcs);//如果不设置概率会出现系统自动赋值，正负无穷，导致节点概率计算出现-inf
                    places[place_name] = make_shared<Place>(place_name, token_num, 1, pre_arcs, post_arcs);//非概率库所则设置为1，使得节点概率计算过程不受影响
                    // 设置权重信息
                    places[place_name]->set_pre_arcs_weights(pre_arcs_weights);
                    places[place_name]->set_post_arcs_weights(post_arcs_weights);
                }

                cout << "成功创建Place: " << place_name << " (前置弧: " << pre_arcs.size()
                    << ", 后置弧: " << post_arcs.size() << ")" << endl;
            }
        }
        else {
            cout << "JSON中没有找到places字段" << endl;
        }

        // 解析 transitions
        if (doc.HasMember("transitions") && doc["transitions"].IsObject()) {
            const auto& transitions_obj = doc["transitions"];
            for (auto it = transitions_obj.MemberBegin(); it != transitions_obj.MemberEnd(); ++it) {
                string transition_name = it->name.GetString();
                const auto& transition_info = it->value;

                if (!transition_info.IsObject()) {
                    cerr << "Transition " << transition_name << " 的信息不是对象" << endl;
                    continue;
                }

                // 检查必需字段
                if (!transition_info.HasMember("pre_arcs") || !transition_info["pre_arcs"].IsObject() ||
                    !transition_info.HasMember("post_arcs") || !transition_info["post_arcs"].IsObject()) {
                    cerr << "Transition " << transition_name << " 缺少必需字段或字段类型错误" << endl;
                    continue;
                }

                vector<string> pre_arcs;
                vector<string> post_arcs;
                unordered_map<string, int> pre_arcs_weights;
                unordered_map<string, int> post_arcs_weights;

                // 解析Transition的弧（库所名称和权重）
                parseArcsWithWeights(transition_info["pre_arcs"], pre_arcs, pre_arcs_weights);
                parseArcsWithWeights(transition_info["post_arcs"], post_arcs, post_arcs_weights);

                // 创建Transition对象 - 检查是否有dual_transition字段
                if (transition_info.HasMember("dual_transition") && transition_info["dual_transition"].IsString()) {
                    string dual_transition = transition_info["dual_transition"].GetString();
                    transitions[transition_name] = make_shared<Transition>(
                        transition_name, dual_transition, pre_arcs_weights, post_arcs_weights);
                }
                else {
                    transitions[transition_name] = make_shared<Transition>(
                        transition_name, pre_arcs_weights, post_arcs_weights);
                }

                cout << "成功创建Transition: " << transition_name
                    << " (输入库所: " << pre_arcs.size()
                    << ", 输出库所: " << post_arcs.size() << ")" << endl;
            }
        }
        else {
            cout << "JSON中没有找到transitions字段" << endl;
        }
    }
    else if (!json_path.empty()) {
        cout << "文件不存在，请输入正确的JSON文件路径！" << endl;
    }
    else {
        cout << "创建空的PetriNet" << endl;
    }

    // 如果成功加载数据，构建缓存结构
    if (!places.empty() && !transitions.empty()) {
        buildCacheStructures();
        cout << "缓存结构构建完成" << endl;
    }
}




size_t PetriNet::getPlaceCount() const {
        return places.size();
    }

size_t PetriNet::getTransitionCount() const {
        return transitions.size();
    }

bool PetriNet::isCacheBuilt() const {
        return cache_built;
    }



    // 获取内部数据的访问函数（根据需要添加）
const unordered_map<string, shared_ptr<Place>>& PetriNet::getPlaces() const { return places; };

//在PetriNet对象中获取特定place，进行变迁使能判断查询
shared_ptr<Place> PetriNet::getOnePlace(string placeName) const {
    const auto& places = getPlaces();
    auto it = places.find(placeName);
    if (it != places.end()) {
        return it->second; 
    }
    else {
        return nullptr; 
    }
}

const unordered_map<string, shared_ptr<Transition>>& PetriNet::getTransitions() const { return transitions; };
//在PetriNet对象中获取特定trans，进行变迁激发
const shared_ptr<Transition> PetriNet::getOneTransition(string transName) const {
    const auto& trans = getTransitions();
    auto it = trans.find(transName);
    if (it != trans.end()) {
        return it->second;
    }
    else {
        return nullptr;
    }
}

//获取marking（token不为0的库所名称）
vector<Place> PetriNet::getPetrinetMarking() const {
    vector<Place> marking;
    unordered_map<string, shared_ptr<Place>> places = getPlaces();
    for (auto& [name, placePtr] : places) {
        if (placePtr->token_ != 0) {
            marking.push_back(*placePtr);
        }
    }
    return marking;
}

//根据marking设置PetriNet对象的token分布
void PetriNet::setPlacesToken(const vector<Place>& marking)
{
    // 1. 清空所有 token
    for (auto& [pname, pptr] : this->places) {
        pptr->set_token(0);
    }

    // 2. 将 marking 中的 token 写回 PetriNet.place
    for (const auto& p : marking) {
        auto it = this->places.find(p.place_name_);
        if (it != this->places.end()) {
            it->second->set_token(p.token_);
        }
    }
}

//两个Node标识相等的判断函数
bool PetriNet::isSameMark(const vector<Place>& a, const vector<Place>& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (a[i].place_name_ != b[i].place_name_) return false;
        if (a[i].token_ != b[i].token_) return false;
    }
    return true;
}


/*可达图函数 所调用的模块*/
//获取可激发变迁
vector<Transition> PetriNet::getFirabledTransition() const {
    vector<Transition> FirabledTransition;
    unordered_map<string, shared_ptr<Transition>> Transitions = getTransitions();

    for (auto& [tname, TransitionPtr] : Transitions) {

        bool firable = true;   // 假设可激发，直到有一个输入库所不满足

        unordered_map<string, int> pre_arcs_weights =
            TransitionPtr->get_pre_arcs_weights();

        for (auto& [pname, weight] : pre_arcs_weights) {

            shared_ptr<Place> inputplacePtr = getOnePlace(pname);

            if (inputplacePtr->get_token() < weight) {
                firable = false;  // 有一个不满足 -> 不可激发
                break;            // 不需要继续检查
            }
        }

        // ⭐ 所有输入库所都满足 -> 可激发，加入结果列表
        if (firable) {
            FirabledTransition.push_back(*TransitionPtr);
        }
    }

    return FirabledTransition;
}

//激发变迁
void PetriNet::FireTransition(Transition trans) {
    unordered_map<string, int> pre_arcs_weights = trans.get_pre_arcs_weights();//input
    for (auto& [pname, weight] : pre_arcs_weights) {
        shared_ptr<Place> inputPlacePtr = getOnePlace(pname);
        inputPlacePtr->del_token(weight);
    }

    unordered_map<string, int> post_arcs_weights = trans.get_post_arcs_weights();//output
    for (auto& [pname, weight] : post_arcs_weights) {
        shared_ptr<Place> outputPlacePtr = getOnePlace(pname);
        outputPlacePtr->add_token(weight);
    }
}



/*符号顺序激发策略*/
//根据符号映射关系，对隶属变迁的若干变迁进行使能判断，缩小判断范围
vector<Transition> PetriNet::getFirabledTransition_forSingleSymbol(vector<string> symbolTransitionSet) const {
    vector<Transition> FirabledTransition_Single;
    // 遍历传入的symbol序列（每个元素是变迁名称）
    for (const string& transName : symbolTransitionSet) {
        // 1. 根据变迁名称获取变迁指针（需处理指针为空的情况）
        shared_ptr<Transition> Judge_transPtr = getOneTransition(transName);
        if (!Judge_transPtr) {
            // 变迁不存在，跳过该symbol
            cerr << "警告：变迁 " << transName << " 不存在，跳过判断！" << endl;
            continue;
        }

        // 2. 初始化可激发标志（默认可激发，直到发现不满足条件的输入库所）
        bool firable = true;

        // 3. 获取该变迁的所有输入库所及弧权重（与原有逻辑一致）
        unordered_map<string, int> pre_arcs_weights = Judge_transPtr->get_pre_arcs_weights();

        // 4. 遍历所有输入库所，检查token数是否≥弧权重
        for (const auto& [pname, weight] : pre_arcs_weights) {
            // 获取输入库所指针
            shared_ptr<Place> inputplacePtr = getOnePlace(pname);
            if (!inputplacePtr) {
                // 库所不存在，视为不可激发
                cerr << "警告：变迁 " << transName << " 的输入库所 " << pname << " 不存在！" << endl;
                firable = false;
                break;
            }

            // 检查token数是否满足权重要求
            if (inputplacePtr->get_token() < weight) {
                firable = false;  // 有一个库所不满足，标记为不可激发
                break;            // 提前退出循环，无需检查剩余库所
            }
        }

        // 5. 若该变迁可激发，加入结果列表
        if (firable) {
            FirabledTransition_Single.push_back(*Judge_transPtr);
        }
    }

    return FirabledTransition_Single;
}




vector<Transition> PetriNet::getFirabledTransition_forSingleSymbol1(unordered_map<string, vector<string>> symbolTransMap, string symbolName) const {
    vector<Transition> FirabledTransition_Single;//最终得到的关于该轮符号的可激发变迁
    vector<string> possibleTransitions;//符号隶属变迁集合，用于验证是否使能

    possibleTransitions = symbolTransMap[symbolName];

    // 遍历传入的symbol序列（每个元素是变迁名称）
    for (const string& transName : possibleTransitions) {
        // 1. 根据变迁名称获取变迁指针（需处理指针为空的情况）
        shared_ptr<Transition> Judge_transPtr = getOneTransition(transName);
        if (!Judge_transPtr) {
            // 变迁不存在，跳过该symbol
            cerr << "警告：变迁 " << transName << " 不存在，跳过判断！" << endl;
            continue;
        }

        // 2. 初始化可激发标志（默认可激发，直到发现不满足条件的输入库所）
        bool firable = true;

        // 3. 获取该变迁的所有输入库所及弧权重（与原有逻辑一致）
        unordered_map<string, int> pre_arcs_weights = Judge_transPtr->get_pre_arcs_weights();

        // 4. 遍历所有输入库所，检查token数是否≥弧权重
        for (const auto& [pname, weight] : pre_arcs_weights) {
            // 获取输入库所指针
            shared_ptr<Place> inputplacePtr = getOnePlace(pname);
            if (!inputplacePtr) {
                // 库所不存在，视为不可激发
                cerr << "警告：变迁 " << transName << " 的输入库所 " << pname << " 不存在！" << endl;
                firable = false;
                break;
            }

            // 检查token数是否满足权重要求
            if (inputplacePtr->get_token() < weight) {
                firable = false;  // 有一个库所不满足，标记为不可激发
                break;            // 提前退出循环，无需检查剩余库所
            }
        }

        // 5. 若该变迁可激发，加入结果列表
        if (firable) {
            FirabledTransition_Single.push_back(*Judge_transPtr);
        }
    }

    return FirabledTransition_Single;
}




//void PetriNet::getReachableGraph() {
//    // 1. 初始标识 m0
//    vector<Place> m0 = this->getPetrinetMarking();
//
//    // 节点列表
//    vector<shared_ptr<Node>> reachable_graph;
//
//    reachable_graph.push_back(make_shared<Node>(
//        0UL,
//        m0,
//        true,
//        vector<tuple<unsigned long, string, unsigned long>>{},
//        true,
//        0.0
//    ));
//
//    bool have_new = true;
//    unsigned long next_id = 1UL;
//
//    while (have_new) {
//        for (size_t node_idx = 0; node_idx < reachable_graph.size(); ++node_idx) {
//
//            // ======================================================
//            // 关键修复：拷贝 shared_ptr，而不是引用它
//            // ======================================================
//            auto node = reachable_graph[node_idx];
//            // ======================================================
//
//            if (node->is_open_) {
//                node->is_open_ = false;
//
//                this->setPlacesToken(node->state_);
//
//                vector<Transition> enabled_transitions = this->getFirabledTransition();
//
//                if (!enabled_transitions.empty()) {
//                    node->is_leaf_ = false;
//                }
//
//                for (const auto& trans : enabled_transitions) {
//                    this->FireTransition(trans);
//
//                    vector<Place> new_mark = this->getPetrinetMarking();
//
//                    bool is_new_mark = true;
//                    unsigned long existing_node_id = 0UL;
//
//                    for (size_t k = 0; k < reachable_graph.size(); ++k) {
//                        if (isSameMark(new_mark, reachable_graph[k]->state_)) {
//                            reachable_graph[k]->fathers_.push_back(
//                                make_tuple(node->id_, trans.get_name(), node->id_)
//                            );
//                            is_new_mark = false;
//                            existing_node_id = reachable_graph[k]->id_;
//                            break;
//                        }
//                    }
//
//                    if (is_new_mark) {
//                        auto new_node = make_shared<Node>(
//                            next_id,
//                            new_mark,
//                            true,
//                            vector<tuple<unsigned long, string, unsigned long>>{
//                            make_tuple(node->id_, trans.get_name(), node->id_)
//                        },
//                            true,
//                            0.0
//                        );
//                        reachable_graph.push_back(new_node);
//                        next_id++;
//                    }
//
//                    this->setPlacesToken(node->state_);
//                }
//            }
//        }
//
//        have_new = false;
//        for (auto& nd : reachable_graph) {
//            if (nd->is_open_) {
//                have_new = true;
//                break;
//            }
//        }
//    }
//
//    // probability part unchanged
//    double all_probability = 0;
//    unordered_map<string, double> leaf_nodes_prob;
//
//    for (auto& node : reachable_graph) {
//        if (node->is_leaf_) {
//            node->node_prob_ = 1.0;
//
//            this->setPlacesToken(node->state_);
//
//            for (auto& [pname, pptr] : this->places) {
//                //if (pptr->get_token() != 0 && pptr->probability_!=inf ) {
//                if (pptr->get_token() != 0 ) {
//                    cout << pptr->place_name_ << endl;
//                    cout << pptr->probability_ << endl;
//                    node->node_prob_ *= pptr->get_probability();
//                }
//            }
//
//            cout << "this node prob is " << node->node_prob_ << endl;
//            all_probability += node->node_prob_;
//
//            string mark_str;
//            for (auto& p : node->state_) {
//                mark_str += p.place_name_ + ":" + to_string(p.token_) + ";";
//            }
//            leaf_nodes_prob[mark_str] = node->node_prob_;
//        }
//
//        cout << "this round prob is up to" << all_probability << endl;
//    }
//
//    this->setPlacesToken(m0);
//
//    cout << "Total probability = " << all_probability << endl;
//    for (auto& kv : leaf_nodes_prob) {
//        cout << "Leaf: " << kv.first << "  prob=" << kv.second << endl;
//    }
//
//    cout << "\nReachable Graph Structure:" << endl;
//    for (auto& node : reachable_graph) {
//        cout << "Node " << node->id_ << " (leaf: " << node->is_leaf_
//            << ", prob: " << node->node_prob_ << ")" << endl;
//        for (auto& father : node->fathers_) {
//            cout << "  <- from Node " << get<2>(father)
//                << " via transition '" << get<1>(father) << "'" << endl;
//        }
//    }
//
//    cout << "可达图大小为" << reachable_graph.size() << endl;
//
//
//}



vector<shared_ptr<Node>> PetriNet::getReachableGraph1(unordered_map<string, vector<string>> symbolTransMap, vector<string> symbolSequence) {
    // 1. 初始标识 m0
    vector<Place> m0 = this->getPetrinetMarking();

    // 返回值：可达图、叶节点、总概率
    vector<shared_ptr<Node>> reachable_graph;
    vector<shared_ptr<Node>> leaf_nodes;
    double all_probability = 0;

    vector<shared_ptr<Node>> open_table;//未拓展节点

    // 1. 先构造初始节点的智能指针（复用同一个指针）
    auto initial_node = make_shared<Node>(
        0UL,          // 第一个参数id：unsigned long
        m0,           // 第二个参数state：vector<Place>
        true,         // 第三个参数is_open：bool
        vector<tuple<unsigned long, string, unsigned long>>{}, // 第四个参数父节点信息：空vector
        true,         // 第五个参数is_leaf：bool
        0.0           // 第六个参数node_prob：double
    );
    // 2. 将同一个智能指针添加到两个容器中
    reachable_graph.push_back(initial_node);
    open_table.push_back(initial_node);



    bool have_new = true;
    unsigned long next_id = 1UL;//初始值设为 1，并通过 UL 后缀显式指定字面量类型
    /*符号顺序策略需要调用的参数*/


    while (!open_table.empty()) {
        vector<shared_ptr<Node>> open_tableRecursive;//open_tableTemp用作拓展的循环
        open_tableRecursive.swap(open_table);//open_table存放激发过后产生的新节点
        if (open_tableRecursive.empty()) {
            break;//#无待拓展结点则退出
        }
        
        if (!symbolSequence.empty()) {//还有符号待定
            string symbolToDecide = symbolSequence.front();//取该轮确定的符号
            symbolSequence.erase(symbolSequence.begin());//并在符号顺序表中删除

            

            for (int i = open_tableRecursive.size()-1;i >= 0;i--) {
                ptrNode node = open_tableRecursive[i];
                if (node->is_open_) {
                    node->is_open_ = false;
                    this->setPlacesToken(node->state_);
                    vector<Transition> enabled_transitions = this->getFirabledTransition_forSingleSymbol1(symbolTransMap, symbolToDecide);
                    if (!enabled_transitions.empty()) {
                        node->is_leaf_ = false;
                    }
                    for (const auto& trans : enabled_transitions) {
                        this->FireTransition(trans);
                        vector<Place> new_mark = this->getPetrinetMarking();
                        bool is_new_mark = true;
                        unsigned long existing_node_id = 0UL;

                        //新旧节点判断
                        for (size_t k = 0; k < reachable_graph.size(); ++k) {
                            if (isSameMark(new_mark, reachable_graph[k]->state_)) {
                                reachable_graph[k]->fathers_.push_back(
                                    make_tuple(node->id_, trans.get_name(), node->id_)
                                );
                                is_new_mark = false;
                                existing_node_id = reachable_graph[k]->id_;
                                break;
                            }
                        }

                        if (is_new_mark) {
                            auto new_node = make_shared<Node>(
                                next_id,
                                new_mark,
                                true,
                                vector<tuple<unsigned long, string, unsigned long>>{
                                make_tuple(node->id_, trans.get_name(), node->id_)},
                                true,
                                0.0
                            );
                            reachable_graph.push_back(new_node);
                            open_table.push_back(new_node);
                            next_id++;
                        }

                        this->setPlacesToken(node->state_);
                    }

                    open_tableRecursive.erase(open_tableRecursive.begin() + i);
                }
            }

            have_new = false;
            for (auto& nd : reachable_graph) {
                if (nd->is_open_) {
                    have_new = true;
                    break;
                }
            }
        }
    }
        // probability part unchanged
    unordered_map<string, double> leaf_nodes_prob;

    for (auto& node : reachable_graph) {
            if (node->is_leaf_) {
                node->node_prob_ = 1.0;

                this->setPlacesToken(node->state_);

                for (auto& [pname, pptr] : this->places) {
                    //if (pptr->get_token() != 0 && pptr->probability_!=inf ) {
                    if (pptr->get_token() != 0) {
                        //cout << pptr->place_name_ << endl;
                        //cout << pptr->probability_ << endl;
                        node->node_prob_ *= pptr->get_probability();
                    }
                }

                //cout << "this node prob is " << node->node_prob_ << endl;
                all_probability += node->node_prob_;

                string mark_str;
                for (auto& p : node->state_) {
                    mark_str += p.place_name_ + ":" + to_string(p.token_) + ";";
                }
                //cout << mark_str << endl;输出叶节点key值
                leaf_nodes_prob[mark_str] = node->node_prob_;
            }

            cout << "this round prob is up to" << all_probability << endl;
        }

    this->setPlacesToken(m0);

    cout << "Total probability = " << all_probability << endl;
    for (auto& kv : leaf_nodes_prob) {
            cout << "Leaf: " << kv.first << "  prob=" << kv.second << endl;
        }

    cout << "\nReachable Graph Structure:" << endl;
    for (auto& node : reachable_graph) {
            cout << "Node " << node->id_ << " (leaf: " << node->is_leaf_
                << ", prob: " << node->node_prob_ << ")" << endl;
        }

    cout << "可达图大小为" << reachable_graph.size() << endl;
    return reachable_graph;
}





/*网络结构的增删*/
void PetriNet::add_arc(const string& start,
    const string& target,
    int weight)
{
    bool start_is_place = (places.find(start) != places.end());
    bool target_is_place = (places.find(target) != places.end());
    bool start_is_trans = (transitions.find(start) != transitions.end());
    bool target_is_trans = (transitions.find(target) != transitions.end());

    // --------------------------
    // Case 1: start = place, target = transition
    // --------------------------
    if (start_is_place && target_is_trans) {
        auto& place = places[start];
        auto& trans = transitions[target];

        // place -> transition：place post -> trans pre
        place->post_arcs_weights_[target] = weight;
        place->post_arcs_.push_back(target);

        trans->pre_arcs_weights_[start] = weight;
        trans->pre_arcs_.push_back(start);

        cache_built = false;
        return;
    }

    // --------------------------
    // Case 2: start = transition, target = place
    // --------------------------
    if (start_is_trans && target_is_place) {
        auto& trans = transitions[start];
        auto& place = places[target];

        // transition -> place：trans post -> place pre
        place->pre_arcs_weights_[start] = weight;
        place->pre_arcs_.push_back(start);

        trans->post_arcs_weights_[target] = weight;
        trans->post_arcs_.push_back(target);

        cache_built = false;
        return;
    }

    cerr << "[Error] Invalid arc: " << start << " -> " << target << endl;
}

void PetriNet::add_place(const string& place_name,
    int8_t token_num,
    double probability,
    const unordered_map<string, int>& place_pre_arcs,
    const unordered_map<string, int>& place_post_arcs)
{
    // 1. 创建 Place 对象（根据是否概率库所选择构造函数）
    shared_ptr<Place> p;

    vector<string> pre_arc_names;
    vector<string> post_arc_names;

    for (const auto& kv : place_pre_arcs)
        pre_arc_names.push_back(kv.first);
    for (const auto& kv : place_post_arcs)
        post_arc_names.push_back(kv.first);

    if (probability > 0) {
        p = make_shared<Place>(place_name, token_num, probability,
            pre_arc_names, post_arc_names);
    }
    else {
        p = make_shared<Place>(place_name, token_num,
            pre_arc_names, post_arc_names);
    }

    // 设置弧权重
    p->set_pre_arcs_weights(place_pre_arcs);
    p->set_post_arcs_weights(place_post_arcs);

    // 插入 PetriNet 的 places 中
    places[place_name] = p;

    // 2. 更新每个 pre_transition 的 post_arcs_weights_
    for (const auto& [trans, weight] : place_pre_arcs) {

        auto trans_it = transitions.find(trans);
        if (trans_it == transitions.end()) {
            cerr << "[Warning] Transition not found: " << trans << endl;
            continue;
        }

        // 更新 transition 的 post_arcs_weights_
        trans_it->second->post_arcs_weights_[place_name] = weight;

        // 更新 transition 的 post_arcs_weights_ 列表
        trans_it->second->post_arcs_.push_back(place_name);
    }

    // 3. 更新每个 post_transition 的 pre_arcs_weights_
    for (const auto& [trans, weight] : place_post_arcs) {

        auto trans_it = transitions.find(trans);
        if (trans_it == transitions.end()) {
            cerr << "[Warning] Transition not found: " << trans << endl;
            continue;
        }

        // 更新 transition 的 pre_arcs_weights_
        trans_it->second->pre_arcs_weights_[place_name] = weight;

        // 更新 transition 的 pre_arcs_weights_ 列表
        trans_it->second->pre_arcs_.push_back(place_name);
    }

    // 4. 如果 cache 已构建，则需要更新 cache
    cache_built = false;
}

void PetriNet::del_place(const string& place_name)
{
    auto it_place = places.find(place_name);
    if (it_place == places.end()) {
        cerr << "[Warning] Place not found: " << place_name << endl;
        return;
    }

    auto place_ptr = it_place->second;

    // --------------------------
    // 1. 先删除所有 pre_arcs 对应的 Transition 中的 post_arcs/post_weight_
    // --------------------------
    const auto& pre_weights = place_ptr->get_pre_arcs_weights();
    for (const auto& [trans_name, weight] : pre_weights) {

        auto it_trans = transitions.find(trans_name);
        if (it_trans == transitions.end()) {
            cerr << "[Warning] Transition not found (pre): " << trans_name << endl;
            continue;
        }

        auto& trans = it_trans->second;

        // 删除 post_arcs_weights_ 中该库所
        trans->post_arcs_weights_.erase(place_name);

        // 删除 post_arcs_weights_ 列表中该库所
        auto& post_arcs = trans->post_arcs_;
        post_arcs.erase(
            remove(post_arcs.begin(), post_arcs.end(), place_name),
            post_arcs.end()
        );
    }

    // --------------------------
    // 2. 删除所有 post_arcs 对应的 Transition 中的 pre_arcs/pre_weight_
    // --------------------------
    const auto& post_weights = place_ptr->get_post_arcs_weights();
    for (const auto& [trans_name, weight] : post_weights) {

        auto it_trans = transitions.find(trans_name);
        if (it_trans == transitions.end()) {
            cerr << "[Warning] Transition not found (post): " << trans_name << endl;
            continue;
        }

        auto& trans = it_trans->second;

        // 删除 pre_arcs_weights_ 中该库所
        trans->pre_arcs_weights_.erase(place_name);

        // 删除 pre_arcs_weights_ 列表中该库所
        auto& pre_arcs = trans->pre_arcs_;
        pre_arcs.erase(
            remove(pre_arcs.begin(), pre_arcs.end(), place_name),
            pre_arcs.end()
        );
    }

    // --------------------------
    // 3. 删除 PetriNet 中的 place
    // --------------------------
    places.erase(place_name);

    // --------------------------
    // 4. 使缓存失效
    // --------------------------
    cache_built = false;
}

void PetriNet::add_transition(const string& tran_name,
    const unordered_map<string, int>& tran_pre_arcs,
    const unordered_map<string, int>& tran_post_arcs)
{
    // 1. 创建 Transition 对象（无对偶版本）
    auto t = make_shared<Transition>(tran_name, tran_pre_arcs, tran_post_arcs);

    // 填写 pre_arcs_ / post_arcs_ 列表
    for (const auto& kv : tran_pre_arcs)
        t->pre_arcs_.push_back(kv.first);

    for (const auto& kv : tran_post_arcs)
        t->post_arcs_.push_back(kv.first);

    // 插入 transitions 表
    transitions[tran_name] = t;

    // 2. 更新所有输入库所： place.post_weight_[tran_name] = weight
    for (const auto& [place_name, weight] : tran_pre_arcs)
    {
        auto it_place = places.find(place_name);
        if (it_place == places.end()) {
            cerr << "[Warning] Place not found (pre): " << place_name << endl;
            continue;
        }

        auto& place = it_place->second;

        // 更新 place 的 post_arcs_weights（→ 变迁）
        place->post_arcs_weights_[tran_name] = weight;

        // 更新 place.post_arcs 列表
        place->post_arcs_.push_back(tran_name);
    }

    // 3. 更新所有输出库所： place.pre_weight_[tran_name] = weight
    for (const auto& [place_name, weight] : tran_post_arcs)
    {
        auto it_place = places.find(place_name);
        if (it_place == places.end()) {
            cerr << "[Warning] Place not found (post): " << place_name << endl;
            continue;
        }

        auto& place = it_place->second;

        // 更新 place 的 pre_arcs_weights（<- 变迁）
        place->pre_arcs_weights_[tran_name] = weight;

        // 更新 place.pre_arcs 列表
        place->pre_arcs_.push_back(tran_name);
    }

    // 4. 缓存失效
    cache_built = false;
}

void PetriNet::del_transition(const string& tran_name)
{
    auto it_trans = transitions.find(tran_name);
    if (it_trans == transitions.end()) {
        cerr << "[Warning] Transition not found: " << tran_name << endl;
        return;
    }

    auto trans = it_trans->second;

    // --------------------------
    // 1. 删除所有 pre_arcs 内库所的 post_arcs_weights/post_arcs_
    // --------------------------
    for (const auto& [place_name, weight] : trans->pre_arcs_weights_)
    {
        auto it_place = places.find(place_name);
        if (it_place == places.end()) {
            cerr << "[Warning] Place not found (pre): " << place_name << endl;
            continue;
        }

        auto& place = it_place->second;

        // 删除 place 的 post_arcs_weights 对应变迁
        place->post_arcs_weights_.erase(tran_name);

        // 删除 place.post_arcs_weights_ 列表
        auto& post_arcs = place->post_arcs_;
        post_arcs.erase(
            remove(post_arcs.begin(), post_arcs.end(), tran_name),
            post_arcs.end()
        );
    }

    // --------------------------
    // 2. 删除所有 post_arcs 内库所的 pre_arcs_weights/pre_arcs_
    // --------------------------
    for (const auto& [place_name, weight] : trans->post_arcs_weights_)
    {
        auto it_place = places.find(place_name);
        if (it_place == places.end()) {
            cerr << "[Warning] Place not found (post): " << place_name << endl;
            continue;
        }

        auto& place = it_place->second;

        // 删除 place 的 pre_arcs_weights 对应变迁
        place->pre_arcs_weights_.erase(tran_name);

        // 删除 place.pre_arcs 列表
        auto& pre_arcs = place->pre_arcs_;
        pre_arcs.erase(
            remove(pre_arcs.begin(), pre_arcs.end(), tran_name),
            pre_arcs.end()
        );
    }

    // --------------------------
    // 3. 从 PN 中删除该变迁
    // --------------------------
    transitions.erase(tran_name);

    // --------------------------
    // 4. 缓存失效
    // --------------------------
    cache_built = false;
}

void PetriNet::sensor_restrict(int row,int column,
    const vector<array<int, 4>>& sensor_data)
{
    // 固定方向顺序：E, S, W, N
    const vector<string> directions = { "E", "S", "W", "N" };

    // 为四个方向创建库所：o1_E, o1_S, o1_W, o1_N
    for (int dir_index = 0; dir_index < 4; ++dir_index) {
        string direction = directions[dir_index];
        string place_name = "o1_" + direction;

        // 添加库所，token=0，概率=0
        add_place(place_name, 0, 0.0, {}, {});
    }

    int total_rooms = row * column;

    // 遍历 sensor_data（每个时间片）
    for (const auto& data : sensor_data) {
        // data = {E_value, S_value, W_value, N_value}

        for (int dir_index = 0; dir_index < 4; ++dir_index) {
            string direction = directions[dir_index];
            string place_name = "o1_" + direction;

            int direction_value = data[dir_index];  // 0 或 1

            for (int room_idx = 1; room_idx <= total_rooms; ++room_idx) {
                // 构造对应的变迁名称
                string transition_name;

                if (direction_value == 0) {
                    transition_name = "t_" + direction + to_string(room_idx);
                }
                else { // direction_value == 1
                    transition_name = "t_" + direction + to_string(room_idx) + "_";
                }

                // 添加弧
                add_arc(place_name, transition_name, 1);
            }
        }
    }

    cout << "观测库所添加完毕" << endl;
}





