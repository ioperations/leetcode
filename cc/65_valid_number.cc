// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com

/*
A valid number can be split up into these components (in order):

A decimal number or an integer.
(Optional) An 'e' or 'E', followed by an integer.
A decimal number can be split up into these components (in order):

(Optional) A sign character (either '+' or '-').
One of the following formats:
One or more digits, followed by a dot '.'.
One or more digits, followed by a dot '.', followed by one or more digits.
A dot '.', followed by one or more digits.
An integer can be split up into these components (in order):

(Optional) A sign character (either '+' or '-').
One or more digits.
For example, all the following are valid numbers: ["2", "0089", "-0.1", "+3.14",
"4.", "-.9", "2e10", "-90E3", "3e+7", "+6e-1", "53.5e93", "-123.456e789"], while
the following are not valid numbers: ["abc", "1a", "1e", "e3", "99e2.5", "--6",
"-+3", "95a54e53"].

Given a string s, return true if s is a valid number.
*/

#include <cctype>
#include <string>
#include <vector>

#include "gtest/gtest.h"

using namespace std;

namespace {
// Recursive-descent parser.
//
// Key semantics: each ParseX() just extracts a valid X at the cursor and
// advances it; it does NOT check that the whole string was consumed. The
// caller is responsible for the end-of-string checks.
class Solution {
   public:
    bool IsNumber(const string& s) {
        if (s.empty()) {
            return false;
        }

        int i = 0;
        if (ParseDecimal(s, i)) {
            if (i == static_cast<int>(s.size())) {
                return true;
            }
            if (ParseExponent(s, i)) {
                return i == static_cast<int>(s.size());
            }
        }

        i = 0;
        if (ParseInteger(s, i)) {
            if (i == static_cast<int>(s.size())) {
                return true;
            }
            if (ParseExponent(s, i)) {
                return i == static_cast<int>(s.size());
            }
        }

        return false;
    }

   private:
    static constexpr char k_plus = '+';
    static constexpr char k_minus = '-';
    static constexpr char k_dot = '.';
    static constexpr char k_e = 'e';
    static constexpr char k_big_e = 'E';

    static bool IsDigit(char c) {
        return std::isdigit(static_cast<unsigned char>(c)) != 0;
    }

    // 0 to 9 sequences.
    static bool ParseDigits(const string& s, int& i) {
        int j = i;
        while (j < static_cast<int>(s.size()) && IsDigit(s[j])) {
            j++;
        }
        if (j == i) {  // Length of the consumed digit run.
            return false;
        }
        i = j;
        return true;
    }

    static void ParseSignedPrefix(const string& s, int& i) {
        if (i < static_cast<int>(s.size()) &&
            (s[i] == k_plus || s[i] == k_minus)) {
            i++;
        }
    }

    bool ParseDecimal(const string& s, int& i) {
        if (i == static_cast<int>(s.size())) {
            return false;
        }

        ParseSignedPrefix(s, i);  // Optionally '+' or '-'.

        if (i == static_cast<int>(s.size())) {
            return false;
        }

        if (ParseDigits(s, i)) {
            if (i == static_cast<int>(s.size())) {
                return false;
            }
            if (s[i] == k_dot) {
                i++;
                // Fractional digits are optional, e.g. "4.".
                ParseDigits(s, i);
                return true;
            }
        } else if (s[i] == k_dot) {
            i++;
            // A dot must be followed by digits, e.g. "-.9" but not ".".
            return ParseDigits(s, i);
        }

        return false;
    }

    // Integer may be only a part of the component, followed by more things.
    bool ParseInteger(const string& s, int& i) {
        if (i == static_cast<int>(s.size())) {
            return false;
        }
        ParseSignedPrefix(s, i);  // Optionally '+' or '-'.
        return ParseDigits(s, i);
    }

    // This is the optional part after a decimal number or an integer.
    bool ParseExponent(const string& s, int& i) {
        if (i == static_cast<int>(s.size())) {
            return false;
        }
        if (s[i] != k_e && s[i] != k_big_e) {
            return false;
        }
        i++;
        return ParseInteger(s, i);
    }
};

// Second solution: a tiny tokenizer-driven parser over a mutable copy.
class Solution2 {
   public:
    bool IsNumber(const std::string& s) {
        m_s = s;
        m_it = m_s.begin();
        return ParseUntrimmedSignedScientificNum();
    }

   private:
    // Parsing expressions.

    bool ParseUntrimmedSignedScientificNum() {
        if (IsEnd()) {
            return false;
        }

        TakeWhileMatches(' ');

        if (!ParseSignedScientificNum()) {
            return false;
        }

        TakeWhileMatches(' ');

        return IsEnd();
    }

    // valid: '1', '1.', '.1', '+.8', '1.1e8', '-1e-10'
    // invalid: '.', ' '
    bool ParseSignedScientificNum() {
        if (IsEnd()) {
            return false;
        }

        TakeSign();

        if (!Match('.')) {
            if (!ParseNum()) {
                return false;
            }
            if (TakeIfMatches('.')) {
                ParseNum();
            }
        } else if (TakeIfMatches('.')) {
            if (!ParseNum()) {
                return false;
            }
        }

        if (TakeIfMatches('e') || TakeIfMatches('E')) {
            if (!ParseSignedNum()) {
                return false;
            }
        }

        return true;
    }

    bool ParseSignedNum() {
        if (IsEnd()) {
            return false;
        }
        TakeSign();
        return ParseNum();
    }

    bool ParseNum() {
        if (IsEnd()) {
            return false;
        }
        if (!Match('0', '9')) {
            return false;
        }

        TakeWhileMatches('0', '9');
        return true;
    }

    // Parser primitives.

    void TakeSign() {
        if (Match('+') || Match('-')) {
            Take();
        }
    }

    void TakeWhileMatches(char c) {
        while (TakeIfMatches(c)) {
        }
    }

    void TakeWhileMatches(char c, char d) {
        while (TakeIfMatches(c, d)) {
        }
    }

    bool TakeIfMatches(char c) {
        if (Match(c)) {
            Take();
            return true;
        }
        return false;
    }

    bool TakeIfMatches(char c, char d) {
        if (Match(c, d)) {
            Take();
            return true;
        }
        return false;
    }

    [[nodiscard]] bool Match(char c) const { return !IsEnd() && *m_it == c; }

    [[nodiscard]] bool Match(char c, char d) const {
        return !IsEnd() && *m_it >= c && *m_it <= d;
    }

    char Take() {
        if (IsEnd()) {
            return '\n';
        }
        return *m_it++;
    }

    [[nodiscard]] bool IsEnd() const { return m_it == m_s.end(); }

    std::string m_s;
    std::string::iterator m_it;
};

TEST(validV, t1) {
    std::string const s = "0";
    bool const expected = true;

    Solution sl;
    bool const ret = sl.IsNumber(s);
    EXPECT_EQ(expected, ret);
}

TEST(validnumberV2, t1) {
    std::string const s = "0";
    bool const expected = true;

    Solution2 sl;
    bool const ret = sl.IsNumber(s);
    EXPECT_EQ(expected, ret);
}

TEST(validV, t2) {
    std::string const s = "e";
    bool const expected = false;

    Solution sl;
    bool const ret = sl.IsNumber(s);
    EXPECT_EQ(expected, ret);
}

TEST(validnumberV2, t2) {
    std::string const s = "e";
    bool const expected = false;

    Solution2 sl;
    bool const ret = sl.IsNumber(s);
    EXPECT_EQ(expected, ret);
}

TEST(validV, t4) {
    std::string const s = ".";
    bool const expected = false;

    Solution sl;
    bool const ret = sl.IsNumber(s);
    EXPECT_EQ(expected, ret);
}

TEST(validnumberV2, t4) {
    std::string const s = ".";
    bool const expected = false;

    Solution2 sl;
    bool const ret = sl.IsNumber(s);
    EXPECT_EQ(expected, ret);
}

TEST(validnumberV2, t5) {
    std::vector<std::string> const inputs = {
        "2",    "0089",  "-0.1", "+3.14", "4.",      "-.9",
        "2e10", "-90E3", "3e+7", "+6e-1", "53.5e93", "-123.456e789"};
    bool const expected = true;

    Solution2 sl;
    for (const auto& value : inputs) {
        bool const ret = sl.IsNumber(value);
        EXPECT_EQ(expected, ret);
    }
}

TEST(validnumberV2, t6) {
    std::vector<std::string> const inputs = {
        "abc", "1a", "1e", "e3", "99e2.5", "--6", "-+3", "95a54e53"};
    bool const expected = false;

    Solution2 sl;
    for (const auto& value : inputs) {
        bool const ret = sl.IsNumber(value);
        EXPECT_EQ(expected, ret);
    }
}

}  // namespace
