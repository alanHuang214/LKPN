#ifndef PLACE_H
#define PLACE_H

#include <string>
#include <vector>
#include <array>
#include<set>
#include<queue>
#include<unordered_map>
#include<unordered_set>
#include<map>
#include <iostream>
#include <filesystem>
#include "rapidjson/document.h"
#include "rapidjson/filereadstream.h"

using namespace std;
class Node;
typedef shared_ptr<Node> ptrNode;
typedef std::weak_ptr<Node> weakPtrNode;


unordered_map<string, vector<int>> get_adjoining_info(int row, int column, const vector<int>& excluded_rooms = {});
unordered_map<string, vector<string>> get_root_symbol(unordered_map<string, vector<int>> adjoining_info);
unordered_map<string, vector<string>> get_symbol(const unordered_map<string, vector<int>>& adjoining_info,int column);
unordered_map<string, vector<string>> get_measure(const unordered_map<string, vector<int>>& adjoining_info);
vector<string> get_symbolSequence(int row, int column, const vector<int>& excluded_rooms = {});


class Place {
public:
    //int id_;                     // 库所id
    string place_name_;          // 库所的名字
    int8_t token_;               // 库所的token数
    double probability_;         // 库所的概率
    vector<string> pre_arcs_;
    vector<string> post_arcs_;
    unordered_map<string, int>pre_arcs_weights_;//激发规则（<输入变迁名,权重>）
    unordered_map<string, int>post_arcs_weights_;//激发规则（<输出变迁名,权重>）


    /*初始化函数*/
    //概率库所
    Place(const string& name, int8_t token, double prob,
        const vector<string>& pre_arcs,
        const vector<string>& post_arcs);
    //普通库所
    Place(const string& name, int8_t token,
        const vector<string>& pre_arcs,
        const vector<string>& post_arcs);

    /*place信息查询*/ 
    string get_name() const;
    double get_probability() const;
    int8_t get_token() const;
    vector<string> get_pre_arcs() const;
    vector<string> get_post_arcs() const;
    /*获取前 / 后置弧权重*/
    unordered_map<string, int> get_pre_arcs_weights() const {
        return pre_arcs_weights_;
    }
    unordered_map<string, int> get_post_arcs_weights() const {
        return post_arcs_weights_;
    }

    /*获取特定弧权重*/
    int get_pre_arc_weight(const string& transition_name) const {
        auto it = pre_arcs_weights_.find(transition_name);
        return (it != pre_arcs_weights_.end()) ? it->second : 0;
    }
    int get_post_arc_weight(const string& transition_name) const {
        auto it = post_arcs_weights_.find(transition_name);
        return (it != post_arcs_weights_.end()) ? it->second : 0;
    }

    /*place对象操作*/
    void set_token(int8_t token);
    void add_token(int8_t token);
    void del_token(int8_t token);
    void set_probability(double prob);
    void set_pre_arcs(const vector<string>& pre_arcs);
    void set_post_arcs(const vector<string>& post_arcs);
    void set_pre_arcs_weights(const unordered_map<string, int>& weights) {
        pre_arcs_weights_ = weights;
    }
    void set_post_arcs_weights(const unordered_map<string, int>& weights) {
        post_arcs_weights_ = weights;
    }

};

class Transition {
public:
    string trans_name_;          // 变迁的名字
    string dual_trans_;          //对偶变迁的名字
    vector<string> pre_arcs_;    // 保存库所和它的前置变迁之间的对应关系
    vector<string> post_arcs_;   // 保存库所和它的后置变迁之间的对应关系
    unordered_map<string, int> pre_arcs_weights_;//激发规则：<输入库所名,权重>
    unordered_map<string, int> post_arcs_weights_;//激发规则：<输出库所名,权重>


    /*初始化函数*/
    //有对偶的变迁
    Transition(const string& name, const string& dual_trans,
        const unordered_map<string, int>& pre_arcs_weights,
        const unordered_map<string, int>& post_arcs_weights) :
        trans_name_(name),
        dual_trans_(dual_trans),
        pre_arcs_weights_(pre_arcs_weights),
        post_arcs_weights_(post_arcs_weights) {}
    //无对偶的变迁
    Transition(const string& name,
        const unordered_map<string, int>& pre_arcs_weights,
        const unordered_map<string, int>& post_arcs_weights) :
        trans_name_(name),
        pre_arcs_weights_(pre_arcs_weights),
        post_arcs_weights_(post_arcs_weights) {}

    /*trans对象信息查询*/
    string get_name() const;
    vector<string> get_pre_arcs() const;
    vector<string> get_post_arcs() const;
    /*获取前 / 后置弧权重*/
    unordered_map<string, int> get_pre_arcs_weights() const {
        return pre_arcs_weights_;
    }
    unordered_map<string, int> get_post_arcs_weights() const {
        return post_arcs_weights_;
    }
};

class PetriNet {
public:
    /*存储所有库所 和 变迁*/
    unordered_map<string, shared_ptr<Place>> places;
    unordered_map<string, shared_ptr<Transition>> transitions;

    // 缓存结构
    bool cache_built = false;
    vector<string> place_names;
    unordered_map<string, size_t> place_index;
    unordered_map<string, size_t> transition_index;
    vector<Place> marking_;//标识(只含有token的place)


    /*可达图节点存储*/
    unordered_map<string, ptrNode> Closed_Table;
    unordered_map<string, ptrNode> Open_Table;


    /*新旧节点判断*/
    bool isSameMark(const vector<Place>& a, const vector<Place>& b);

    void buildCacheStructures();
    void parseArcsWithWeights(const rapidjson::Value& arcs,vector<string>& arc_list,
        unordered_map<string, int>& weight_map);

    // 显式构造函数，对应Python版本
    explicit PetriNet(const string& json_path = "");

    // 其他成员函数...
    bool isCacheBuilt() const;

    // 获取内部数据的访问函数（根据需要添加）
    const unordered_map<string, shared_ptr<Place>>& getPlaces() const;
    shared_ptr<Place> getOnePlace(string placeName) const;


    const unordered_map<string, shared_ptr<Transition>>& getTransitions() const;
    const shared_ptr<Transition> getOneTransition(string transName) const;


    size_t getPlaceCount() const;
    size_t getTransitionCount() const;


    vector<Place> getPetrinetMarking() const;//获取当前网络中token不为零的库所vector
    void setPlacesToken(const vector<Place>& marking);
    vector<Transition> getFirabledTransition() const;
    void FireTransition(Transition trans);

    /*符号顺序激发策略*/
    vector<Transition> getFirabledTransition_forSingleSymbol(vector<string> symbolSequence) const;

    vector<Transition> getFirabledTransition_forSingleSymbol1(unordered_map<string, vector<string>> symbolTransMap, string symbolName) const;




    /*网络结构的增删*/
    void add_arc(const std::string& start,
        const std::string& target,
        int weight);

    void add_place(const std::string& place_name,
        int8_t token_num,
        double probability,
        const unordered_map<string, int>& place_pre_arcs,
        const unordered_map<string, int>& place_post_arcs);
    void del_place(const std::string& place_name);

    void add_transition(const std::string& tran_name,
        const std::unordered_map<std::string, int>& tran_pre_arcs,
        const std::unordered_map<std::string, int>& tran_post_arcs);

    void del_transition(const std::string& tran_name);

    /*观测库所的约束建立*/
    void sensor_restrict(int row,int column,
        const vector<array<int, 4>>& sensor_data);



    /*可达图函数以及改进*/
    //void getReachableGraph();
    vector<shared_ptr<Node>> getReachableGraph1(unordered_map<string, vector<string>> symbolTransMap, vector<string> symbolSequence);


};



/* 节点类 */
class Node {//每一个节点包括标识、是否为新节点、达到该标识所激发的变迁集、变迁对应父节点集、是否为叶节点、到达叶子节点的概率
public:
    unsigned long id_;//节点标号
    vector<Place> state_;//标识(只含有token的place)
    bool is_open_;//是否在open表中（是否为新节点）
    vector<std::tuple<unsigned long, string, unsigned long>> fathers_;//父节点（id、激发变迁、父节点指针)
    bool is_leaf_;//是否为叶节点
    double node_prob_;//节点概率


    // 构造函数1：接受 weakPtrNode 向量
    Node(unsigned long id,
        vector<Place> state,
        bool is_open,
        vector<std::tuple<unsigned long, string, unsigned long>> fathers,
        bool is_leaf,
        double node_prob);

    // 析构函数
    ~Node() { // 调试日志（可选）std::cout << "Node " << id_ << " 析构完成" << std::endl;
    }
};



#endif