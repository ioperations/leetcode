// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com

//
// Created by ioperations on 2023/5/19.
//

#include <map>
#include <optional>

#include "gtest/gtest.h"

namespace {

template <typename K, typename V>
class LRUCache final {
   public:
    LRUCache(const LRUCache&) = delete;
    LRUCache& operator=(const LRUCache&) = delete;
    LRUCache(LRUCache&&) = delete;
    LRUCache& operator=(LRUCache&&) = delete;
    explicit LRUCache(int capability)
        : m_head(new Node()), m_tail(new Node()), m_capability(capability) {
        m_head->m_next = m_tail;
        m_tail->m_pre = m_head;
        m_head->m_pre = nullptr;
        m_tail->m_next = nullptr;
    }

    ~LRUCache() {
        Node const* p = m_head;
        while (p) {
            Node const* const q = p;
            p = p->m_next;
            delete q;
        }
    }

    std::optional<V> Get(const K& key) {
        if (m_map.find(key) != m_map.end()) {
            DelNode(m_map[key]);
            AddToFirstNode(m_map[key]);
            return m_map[key]->m_value;
        }
        return std::nullopt;
    }

    void Set(const K& key, const V& value) {
        if (m_map.find(key) != m_map.end()) {
            m_map[key]->m_value = value;
            DelNode(m_map[key]);
            AddToFirstNode((m_map[key]));
        } else {
            Node* p = new Node();
            p->m_key = key;
            p->m_value = value;

            m_map[key] = p;
            AddToFirstNode(p);
            if (m_map.size() > m_capability) {
                DelLastNode();
            }
        }
    }

   private:
    struct Node {
        K m_key;
        V m_value;
        Node* m_pre;
        Node* m_next;
    };

    void AddToFirstNode(Node* node) {
        m_head->m_next->m_pre = node;
        node->m_pre = m_head;
        node->m_next = m_head->m_next;
        m_head->m_next = node;
    }

    void DelNode(Node* node) {
        node->m_pre->m_next = node->m_next;
        node->m_next->m_pre = node->m_pre;
    }

    void DelLastNode() {
        Node const* const p = m_tail->m_pre;

        m_tail->m_pre = p->m_pre;
        p->m_pre->m_next = m_tail;

        m_map.erase(p->m_key);
        delete p;
    }

    Node* m_head;
    Node* m_tail;
    std::map<K, Node*> m_map;
    int m_capability;
};

TEST(Lru, t1) {
    LRUCache<int, int> lru(3);
    lru.Set(10, 10);
    lru.Set(0, 0);
    lru.Set(1, 1);
    lru.Set(2, 2);

    auto ret = lru.Get(10);
    EXPECT_EQ(true, !ret);

    ret = lru.Get(1);

    EXPECT_EQ(1, ret);
}

}  // namespace
