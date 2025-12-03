#include<iostream>
#include <chrono>
#include"Petrinet.h"
using namespace std;



///*获取相邻房间信息*/
//unordered_map<string, vector<int>> get_adjoining_info(int row, int column, const vector<int>& excluded_rooms = {}) {
//    unordered_map<string, vector<int>> result;
//    unordered_set<int> excluded(excluded_rooms.begin(), excluded_rooms.end());
//
//    for (int r = 1; r <= row; r++) {
//        for (int c = 1; c <= column; c++) {
//            int room = (r - 1) * column + c;
//            if (excluded.count(room)) continue;
//
//            vector<int> neighbors = { room }; // 包含自身
//
//            // 检查四个方向
//            if (r > 1) { // 上
//                int up = room - column;
//                if (!excluded.count(up)) neighbors.push_back(up);
//            }
//            if (r < row) { // 下
//                int down = room + column;
//                if (!excluded.count(down)) neighbors.push_back(down);
//            }
//            if (c > 1) { // 左
//                int left = room - 1;
//                if (!excluded.count(left)) neighbors.push_back(left);
//            }
//            if (c < column) { // 右
//                int right = room + 1;
//                if (!excluded.count(right)) neighbors.push_back(right);
//            }
//
//            result[to_string(room)] = neighbors;
//        }
//    }
//
//    // 打印结果
//    for (const auto& pair : result) {
//        cout << "Room " << pair.first << ": ";
//        for (int room : pair.second) {
//            cout << room << " ";
//        }
//        cout << endl;
//    }
//    return result;
//}
//
///*获取根节点的“符号-隶属变迁”映射关系*/
//unordered_map<string, vector<string>> get_root_symbol(unordered_map<string, vector<int>> adjoining_info) {
//    unordered_map<string, vector<string>>root_symbol;
//    // 1. 填充unordered_map：同一个Key的元素追加到同一个vector中
//    for (const auto& pair : adjoining_info) {
//        const string key = "X" + pair.first + ",0"; // 构造Key（如X2,0）
//        // 追加第一个元素：t_X2
//        root_symbol[key].push_back("t_X" + pair.first);
//        // 追加第二个元素：t_X2_
//        root_symbol[key].push_back("t_X" + pair.first + "_");
//    }
//
//    // 2. 打印unordered_map的完整信息（验证Key对应多元素vector）
//    cout << "\n===== root_symbol 详细信息 =====" << endl;
//    for (const auto& um_pair : root_symbol) {
//        cout << "Key: " << um_pair.first << " | Value: [";
//        const auto& vec = um_pair.second;
//        for (size_t i = 0; i < vec.size(); ++i) {
//            cout << vec[i];
//            if (i != vec.size() - 1) {
//                cout << ", ";
//            }
//        }
//        cout << "]" << endl;
//    }
//    //// 3. 示例：根据Key（如X2,0）查询对应的vector
//    //cout << "\n===== 按Key查询示例 =====" << endl;
//    //string target_key = "X2,0";
//    //auto it = root_symbol.find(target_key);
//    //if (it != root_symbol.end()) {
//    //    cout << "查询Key \"" << target_key << "\" 结果：[";
//    //    for (size_t i = 0; i < it->second.size(); ++i) {
//    //        cout << it->second[i];
//    //        if (i != it->second.size() - 1) {
//    //            cout << ", ";
//    //        }
//    //    }
//    //    cout << "]" << endl;
//    //}
//    //else {
//    //    cout << "Key \"" << target_key << "\" 不存在！" << endl;
//    //}
//    return root_symbol;
//};
//
///*获取1时刻节点的“符号-隶属变迁”映射关系*/
//unordered_map<string, vector<string>> get_symbol(
//    const unordered_map<string, vector<int>>& adjoining_info,
//    int column  // 列数，用于推导南北方向（S/N）
//) {
//    unordered_map<string, vector<string>> symbol;
//
//    // 遍历邻接信息的每个键值对（key=房间号字符串，value=相邻房间列表）
//    for (const auto& adj_pair : adjoining_info) {
//        // 1. 提取当前房间号（string转int）
//        const string& current_room_str = adj_pair.first;
//        int current_room;
//        try {
//            current_room = stoi(current_room_str); // 字符串转数字，处理异常
//        }
//        catch (const invalid_argument& e) {
//            cerr << "错误：房间号 " << current_room_str << " 不是有效数字！" << endl;
//            continue;
//        }
//        catch (const out_of_range& e) {
//            cerr << "错误：房间号 " << current_room_str << " 超出整数范围！" << endl;
//            continue;
//        }
//
//        // 2. 初始化方向列表（默认包含F），但先存原始方向，后续拼接
//        vector<string> raw_directions = { "F" };
//
//        // 3. 遍历当前房间的所有相邻房间，推导方向
//        const vector<int>& adjacent_rooms = adj_pair.second;
//        for (int adjacent_room : adjacent_rooms) {
//            if (adjacent_room == current_room - 1) {
//                // 西（W）：当前房间号-1
//                raw_directions.push_back("W");
//            }
//            else if (adjacent_room == current_room + 1) {
//                // 东（E）：当前房间号+1
//                raw_directions.push_back("E");
//            }
//            else if (adjacent_room == current_room - column) {
//                // 南（S）：当前房间号 - 列数
//                raw_directions.push_back("S");
//            }
//            else if (adjacent_room == current_room + column) {
//                // 北（N）：当前房间号 + 列数
//                raw_directions.push_back("N");
//            }
//            else if (adjacent_room == current_room) {
//                // 停留（P）：相邻房间=当前房间
//                raw_directions.push_back("P");
//            }
//            // 无匹配条件则不添加方向
//        }
//
//        // 4. 核心调整：拼接目标Value（t_X{房间号}{方向}）+ 调整Key格式
//        vector<string> target_directions; // 存储拼接后的方向字符串
//        for (const string& dir : raw_directions) {
//            // 拼接规则：t_X + 房间号 + 方向（如 t_X2F、t_X2P）
//            string target_str = "t_X" + current_room_str + dir;
//            target_directions.push_back(target_str);
//        }
//        // 调整Key格式：X{房间号},1（如 X2,1）
//        string target_key = "X" + current_room_str + ",1";
//        // 将拼接后的结果存入symbol
//        symbol[target_key] = target_directions;
//    }
//
//    // 打印调整后的结果（验证格式）
//    cout << "===== 调整后房间方向列表 =====" << endl;
//    for (const auto& pair : symbol) {
//        cout << "Key: " << pair.first << " | Value: [";
//        const auto& dirs = pair.second;
//        for (size_t i = 0; i < dirs.size(); ++i) {
//            cout << dirs[i];
//            if (i != dirs.size() - 1) {
//                cout << ", ";
//            }
//        }
//        cout << "]" << endl;
//    }
//    return symbol;
//}
//
///*获取测量节点的“符号-隶属变迁”映射关系*/
//unordered_map<string, vector<string>> get_measure(
//    const unordered_map<string, vector<int>>& adjoining_info
//) {
//    unordered_map<string, vector<string>> measure;
//    // 定义四个方向（E/S/W/N）
//    const vector<string> Measure = { "E", "S", "W", "N" };
//
//    // 第一层循环：遍历四个方向
//    for (const string& dir : Measure) {
//        // 第二层循环：遍历adjoining_info的所有key（房间号字符串）
//        for (const auto& adj_pair : adjoining_info) {
//            const string& room_str = adj_pair.first; // 房间号（如"2"、"3"）
//
//            // 拼接目标字符串：方向 + 房间号（如"E2"、"S3"）
//            string target_str = dir + room_str;
//
//            // 追加到对应方向的vector中（支持多个元素，此处示例追加2个，可按需调整）
//            measure[dir].push_back("t_" + target_str);          // 如 "E2"
//            measure[dir].push_back("t_" + target_str + "_");    // 如 "E2_"（可选，按需求保留/删除）
//        }
//    }
//
//    // 打印验证：输出measure的完整内容
//    cout << "\n===== measure 详细信息 =====" << endl;
//    for (const auto& um_pair : measure) {
//        cout << "Key: " << um_pair.first << " | Value: [";
//        const auto& vec = um_pair.second;
//        for (size_t i = 0; i < vec.size(); ++i) {
//            cout << vec[i];
//            if (i != vec.size() - 1) {
//                cout << ", ";
//            }
//        }
//        cout << "]" << endl;
//    }
//
//    return measure;
//}






int main() {
    auto start_time = std::chrono::steady_clock::now();
    /*读取json文件实例化对象net*/
	 PetriNet net("./data/spn.json");

     int row = 2;
     int column = 2;
     array<int, 4> one_sensor = { 0,1,1,1 };
     vector<array<int, 4>> sensor_data = { one_sensor };
     net.sensor_restrict(row, column, sensor_data);
     cerr << "debug start\n";

     /*获取token不为0的库所名称，并逐个输出*/
      /*vector<Place> marking = net.getPetrinetMarking();
       for (const auto& place : marking) {
         std::cout << "Place name: " << place.place_name_
             << ", token: " << static_cast<int>(place.token_)
             << ", probability: " << place.probability_
             << std::endl;
     }
     */


     /*获取使能变迁*/
     /*vector<Transition> FirabledTransition = net.getFirabledTransition();
     for (const auto& Transition : FirabledTransition) {
         std::cout << "Transition name: " << Transition.trans_name_
             << std::endl;
     }*/

     //const vector<int> excluded_rooms = { 3, 7, 12, 17, 21, 23, 24, 30, 31, 33, 34, 37, 39, 40, 42, 44, 46, 47, 48, 53, 59, 63 };
     const vector<int> excluded_rooms = {};

     unordered_map<string, vector<int>> adjoining_info = get_adjoining_info(row, column, excluded_rooms);
     unordered_map<string, vector<string>> root_symbol = get_root_symbol(adjoining_info);
     unordered_map<string, vector<string>> symbol = get_symbol(adjoining_info, column);
     unordered_map<string, vector<string>> measure = get_measure(adjoining_info);
     unordered_map<string, vector<string>> symbolTransMap;
     for (const auto& pair : root_symbol) {
         symbolTransMap.insert(pair);
     }
     for (const auto& pair : symbol) {
         symbolTransMap.insert(pair);
     }
     for (const auto& pair : measure) {
         symbolTransMap.insert(pair);
     }

     vector<string> symbolSequence = get_symbolSequence(row, column, excluded_rooms);



     ///*根节点*/
     //unordered_map<string, vector<string>>root_symbol;
     //root_symbol = get_root_symbol(adjoining_info);

     ///*转移层*/
     //unordered_map<string, vector<string>>current_symbol;
     //current_symbol = get_symbol(adjoining_info, column);

     ///*测量层*/
     //unordered_map<string, vector<string>>measure;
     //measure = get_measure(adjoining_info);


     ///*对于单个符号的变迁使能判断*/
     //vector<string> judge_symbol = root_symbol["X1,0"];
     //vector<Transition> st = net.getFirabledTransition_forSingleSymbol(judge_symbol);
     //for (int i = 0; i < st.size();i++) {
     //    cout << st[i].trans_name_ << endl;
     //}



     /*激发使能变迁*/
     //Transition test_trans = FirabledTransition[0];
     //cout << test_trans.trans_name_ << endl;
     //unordered_map<string, shared_ptr<Place>> Places = net.getPlaces();
     //shared_ptr<Place>& test_place_ptr = Places["X19,0_"];
     //cout << "fire前X19,0_的token为" << static_cast<int>(test_place_ptr->token_)<< "\n" << endl;
     //net.FireTransition(test_trans);
     //cout << "fire后X19,0_的token为" << static_cast<int>(test_place_ptr->token_) << "\n" << endl;


     /* 实例化节点，添加到open、closed表 */
     //vector < Place > marking = net.getPetrinetMarking();

     //net.getReachableGraph();
     net.getReachableGraph1(symbolTransMap, symbolSequence);
     //cout << "可达图大小为" << net.Closed_Table.size() << endl;



     auto end_time = std::chrono::steady_clock::now();
     auto duration_seconds = std::chrono::duration_cast<std::chrono::duration<double>>(end_time - start_time).count();
     std::cout << "总耗时（秒）：" << duration_seconds << " s" << std::endl;


     //auto duration_us = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time).count();
     //std::cout << "总耗时（微秒）：" << duration_us << " us" << std::endl;
     /*
    cout << "Places count: " << net.getPlaceCount() << endl;
    cout << "Transitions count: " << net.getTransitionCount() << endl;
    cout << "Cache built: " << net.isCacheBuilt() << endl;*/
	return 0;


}