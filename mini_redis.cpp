#include <iostream>
#include <unordered_map>
#include <chrono>
#include <string>
#include <sstream>
#include <list>
#include <fstream>
#include <cctype>

using namespace std;
using namespace std::chrono;

class KVStore {
private:
    struct Node {
        string key;
        string value;
    };

    list<Node> order;
    unordered_map<string, list<Node>::iterator> location;
    unordered_map<string, steady_clock::time_point> expiry;
    size_t capacity;

public:
    KVStore(size_t cap = 5) : capacity(cap) {}

    void set(const string& key, const string& value, int ttlSeconds = -1) {
        auto it = location.find(key);
        if (it != location.end()) {
            it->second->value = value;
            order.splice(order.begin(), order, it->second);
        } else {
            if (order.size() >= capacity) {
                evict();
            }
            order.push_front({key, value});
            location[key] = order.begin();
        }

        if (ttlSeconds > 0) {
            expiry[key] = steady_clock::now() + seconds(ttlSeconds);
        } else {
            expiry.erase(key);
        }
    }

    string get(const string& key) {
        if (isExpired(key)) {
            del(key);
            return "not found";
        }
        auto it = location.find(key);
        if (it == location.end()) return "not found";

        order.splice(order.begin(), order, it->second);
        return it->second->value;
    }

    void del(const string& key) {
        auto it = location.find(key);
        if (it != location.end()) {
            order.erase(it->second);
            location.erase(it);
        }
        expiry.erase(key);
    }

    bool exists(const string& key) {
        if (isExpired(key)) {
            del(key);
            return false;
        }
        return location.find(key) != location.end();
    }

    void save(const string& filename) {
        ofstream out(filename);
        for (auto& node : order) {
            out << node.key << "\t" << node.value << "\n";
        }
    }

    void load(const string& filename) {
        ifstream in(filename);
        string key, value;
        while (in >> key >> value) {
            set(key, value);
        }
    }

private:
    bool isExpired(const string& key) {
        auto it = expiry.find(key);
        if (it == expiry.end()) return false;
        return steady_clock::now() > it->second;
    }

    void evict() {
        if (order.empty()) return;
        auto& last = order.back();
        location.erase(last.key);
        expiry.erase(last.key);
        order.pop_back();
    }
};

int main() {
    KVStore db(5);
    db.load("store.txt");

    string line;
    cout << "Mini Redis - type SET/GET/DEL/EXISTS/SAVE or exit\n";

    while (true) {
        cout << "> ";
        if (!getline(cin, line)) break;
        if (line.empty()) continue;

        stringstream ss(line);
        string command;
        ss >> command;
        for (auto& c : command) c = toupper(static_cast<unsigned char>(c));

        if (command == "EXIT") break;

        if (command == "SET") {
            string key, value;
            int ttl = -1;
            ss >> key >> value;
            ss >> ttl;
            if (ttl <= 0) ttl = -1;
            db.set(key, value, ttl);
            cout << "OK\n";
        }
        else if (command == "GET") {
            string key;
            ss >> key;
            cout << db.get(key) << "\n";
        }
        else if (command == "DEL") {
            string key;
            ss >> key;
            db.del(key);
            cout << "OK\n";
        }
        else if (command == "EXISTS") {
            string key;
            ss >> key;
            cout << (db.exists(key) ? "true" : "false") << "\n";
        }
        else if (command == "SAVE") {
            db.save("store.txt");
            cout << "saved\n";
        }
        else {
            cout << "unknown command\n";
        }
    }

    db.save("store.txt");
    return 0;
}
