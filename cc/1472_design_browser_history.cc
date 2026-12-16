// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*You have a browser of one tab where you start on the homepage and you can
visit another url, get back in the history number of steps or move forward in
the history number of steps.

Implement the BrowserHistory class:

BrowserHistory(string homepage) Initializes the object with the homepage of the
browser. void visit(string url) Visits url from the current page. It clears up
all the forward history. string back(int steps) Move steps back in history. If
you can only return x steps in the history and steps > x, you will return only x
steps. Return the current url after moving back in history at most steps.
string forward(int steps) Move steps forward in history. If you can only forward
x steps in the history and steps > x, you will forward only x steps. Return the
current url after forwarding in history at most steps.*/

#include <string>
#include <utility>

#include "gtest/gtest.h"

namespace {

class BrowserHistory {
    /*
        1 <= homepage.length <= 20
        1 <= url.length <= 20
        1 <= steps <= 100
        homepage and url consist of  '.' or lower case English letters.
        At most 5000 calls will be made to visit, back, and forward.
    */
   public:
    BrowserHistory(const BrowserHistory&) = delete;
    BrowserHistory& operator=(const BrowserHistory&) = delete;
    BrowserHistory(BrowserHistory&&) = delete;
    BrowserHistory& operator=(BrowserHistory&&) = delete;
    explicit BrowserHistory(const std::string& homepage)
        : m_home_page(new Node(homepage)), m_curr_page(m_home_page) {}

    ~BrowserHistory() { DeleteNode(m_home_page); }

    void Visit(const std::string& url) {
        Node* const new_page = new Node(url);
        DeleteNode(m_curr_page->m_next);
        new_page->m_prev = m_curr_page;
        m_curr_page->m_next = new_page;
        m_curr_page = new_page;
    }

    std::string Back(int steps) {
        while (steps > 0 && m_curr_page->m_prev != nullptr) {
            m_curr_page = m_curr_page->m_prev;
            --steps;
        }
        return m_curr_page->m_url;
    }

    std::string Forward(int steps) {
        while (steps > 0 && m_curr_page->m_next != nullptr) {
            m_curr_page = m_curr_page->m_next;
            --steps;
        }
        return m_curr_page->m_url;
    }

   private:
    struct Node {
        explicit Node(std::string url) : m_url(std::move(url)) {}

        Node* m_next{nullptr};
        std::string m_url;
        Node* m_prev{nullptr};
    };

    static void DeleteNode(Node* head) {
        while (head != nullptr) {
            Node* const next = head->m_next;
            delete head;
            head = next;
        }
    }

    Node* m_home_page;
    Node* m_curr_page;
};

class BrowserHistorySysV2 {
   public:
    BrowserHistorySysV2(const BrowserHistorySysV2&) = delete;
    BrowserHistorySysV2& operator=(const BrowserHistorySysV2&) = delete;
    BrowserHistorySysV2(BrowserHistorySysV2&&) = delete;
    BrowserHistorySysV2& operator=(BrowserHistorySysV2&&) = delete;
    BrowserHistorySysV2(const std::string& homepage, int max_count)
        : m_head(new Node("head")),
          m_tail(new Node("end")),
          m_current_size(1),
          m_capability(max_count) {
        m_head->m_next = m_tail;
        m_tail->m_prev = m_head;

        Node* const page = new Node(homepage);
        AddToHead(page);
        m_current = page;
    }

    ~BrowserHistorySysV2() {
        Node const* node = m_head;
        while (node != nullptr) {
            Node const* const next = node->m_next;
            delete node;
            node = next;
        }
    }

    int Visit(const std::string& url) {
        if (m_current->m_url == url) {
            return m_current_size;
        }

        CleanNodeToHead();

        Node* const page = new Node(url);
        AddToHead(page);
        ++m_current_size;
        m_current = page;

        if (m_current_size > m_capability) {
            DeleteLastNode();
        }
        return m_current_size;
    }

    std::string Back() {
        if (m_current->m_next != m_tail) {
            m_current = m_current->m_next;
        }
        return m_current->m_url;
    }

    std::string Forward() {
        if (m_current->m_prev != m_head) {
            m_current = m_current->m_prev;
        }
        return m_current->m_url;
    }

   private:
    struct Node {
        explicit Node(std::string url) : m_url(std::move(url)) {}

        Node* m_next{nullptr};
        std::string m_url;
        Node* m_prev{nullptr};
    };

    void CleanNodeToHead() {
        Node const* node = m_current->m_prev;
        while (node != m_head) {
            Node const* const prev = node->m_prev;
            delete node;
            node = prev;
            --m_current_size;
        }

        m_head->m_next = m_current;
        m_current->m_prev = m_head;
    }

    void AddToHead(Node* n) {
        m_head->m_next->m_prev = n;
        n->m_next = m_head->m_next;
        n->m_prev = m_head;
        m_head->m_next = n;
    }

    void DeleteLastNode() {
        Node const* const target = m_tail->m_prev;
        target->m_prev->m_next = target->m_next;
        target->m_next->m_prev = target->m_prev;
        delete target;
        --m_current_size;
    }

    Node* m_current = nullptr;
    Node* m_head;
    Node* m_tail;
    int m_current_size = 0;
    int m_capability;
};

TEST(DesignBrowserHistoryV2, t1) {
    BrowserHistorySysV2 br("w3.huawei.com", 10);
    int ret = br.Visit("google.com");
    EXPECT_EQ(ret, 2);
    auto r = br.Back();
    EXPECT_EQ(r, "w3.huawei.com");
    r = br.Forward();
    EXPECT_EQ(r, "google.com");
    r = br.Forward();
    EXPECT_EQ(r, "google.com");
    ret = br.Visit("baidu.com");
    EXPECT_EQ(ret, 3);
    ret = br.Visit("youtube.com");
    EXPECT_EQ(ret, 4);
    r = br.Back();
    EXPECT_EQ(r, "baidu.com");
    ret = br.Visit("baidu.com");
    EXPECT_EQ(ret, 4);

    r = br.Back();
    EXPECT_EQ(r, "google.com");
    ret = br.Visit("mails.huawei.com");
    EXPECT_EQ(ret, 3);
}

TEST(DesignBrowserHistoryV2, t2) {
    BrowserHistorySysV2 br("www.huawei.com", 3);
    int ret = br.Visit("w3.huawei.com");
    EXPECT_EQ(ret, 2);
    ret = br.Visit("w4.huawei.com");
    EXPECT_EQ(ret, 3);
    auto const r = br.Back();
    EXPECT_EQ(r, "w3.huawei.com");
    ret = br.Visit("www.huawei.com");
    EXPECT_EQ(ret, 3);
    ret = br.Visit("w5.huawei.com");
    EXPECT_EQ(ret, 3);

    ret = br.Visit("w6.huawei.com");
    EXPECT_EQ(ret, 3);
}

/**
 * Your BrowserHistory object will be instantiated and called as such:
 * BrowserHistory* obj = new BrowserHistory(homepage);
 * obj->visit(url);
 * string param_2 = obj->back(steps);
 * string param_3 = obj->forward(steps);
 */

TEST(DesignBrowserHistory, t1) {
    // Explanation:
    auto* browser_history = new BrowserHistory("leetcode.com");
    // You are in "leetcode.com". Visit "google.com"
    browser_history->Visit("google.com");
    browser_history->Visit("facebook.com");

    auto const ret = browser_history->Back(2);
    EXPECT_EQ("leetcode.com", ret);

    browser_history->Visit("linkedin.com");

    // You are in "linkedin.com", you cannot move forward any steps.
    auto const ret1 = browser_history->Forward(2);
    EXPECT_EQ("linkedin.com", ret1);

    // "google.com". return "google.com"
    auto const ret2 = browser_history->Back(2);

    EXPECT_EQ("leetcode.com", ret2);
    // You are in "google.com", you can move back only one step to
    // "leetcode.com". return "leetcode.com"
    auto const ret3 = browser_history->Back(7);

    EXPECT_EQ("leetcode.com", ret3);
    delete browser_history;
}

TEST(DesignBrowserHistory, t2) {
    // Input:
    // ["BrowserHistory","visit","visit","visit","back","back","forward","visit","forward","back","back"]
    // [["leetcode.com"],["google.com"],["facebook.com"],["youtube.com"],[1],[1],[1],["linkedin.com"],[2],[2],[7]]
    // Output:
    // [null,null,null,null,"facebook.com","google.com","facebook.com",null,"linkedin.com","google.com","leetcode.com"]

    // Explanation:
    auto* browser_history = new BrowserHistory("leetcode.com");
    // You are in "leetcode.com". Visit "google.com"
    browser_history->Visit("google.com");
    // You are in "google.com". Visit "facebook.com"
    browser_history->Visit("facebook.com");
    // You are in "facebook.com". Visit "youtube.com"
    browser_history->Visit("youtube.com");
    // You are in "youtube.com", move back to "facebook.com" return
    // "facebook.com"
    auto const ret = browser_history->Back(1);
    EXPECT_EQ("facebook.com", ret);

    // You are in "facebook.com", move back to "google.com" return "google.com"
    auto const ret1 = browser_history->Back(1);
    EXPECT_EQ("google.com", ret1);

    // You are in "google.com", move forward to "facebook.com" return
    // "facebook.com"
    auto const ret2 = browser_history->Forward(1);

    EXPECT_EQ("facebook.com", ret2);

    // You are in "facebook.com". Visit "linkedin.com"
    browser_history->Visit("linkedin.com");

    // You are in "linkedin.com", you cannot move forward any steps.
    auto const ret3 = browser_history->Forward(2);
    // You are in "linkedin.com", move back two steps to "facebook.com" then to
    // "google.com". return "google.com"
    auto const ret4 = browser_history->Back(2);

    EXPECT_EQ("google.com", ret4);
    // You are in "google.com", you can move back only one step to
    // "leetcode.com". return "leetcode.com"
    auto const ret5 = browser_history->Back(7);

    EXPECT_EQ("leetcode.com", ret5);
    delete browser_history;
}

}  // namespace
