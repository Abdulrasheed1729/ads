//
// Created by rasheed on 2026/11/09.
//

#ifndef ADS_UTILS_H
#define ADS_UTILS_H
#include <iostream>
#include <algorithm>
#include <random>
#include <tuple>
#include <source_location>
#include <string_view>
#include <unordered_map>

inline
void
ads_assert(const bool condition,
           const std::string_view message,
           const std::source_location& location = std::source_location::current()
)
{
    if (not condition) [[unlikely]]
    {
        std::println(std::cerr, "{}:{} ({}): {}", location.file_name(), location.line(), location.function_name(),
                     message);
        std::exit(1);
    }
}

#define ADS_ASSERT(condition, message) ads_assert(condition, message)

inline
char
get_random_from_str(const std::string_view& str)
{
    ADS_ASSERT(!str.empty(), "cannot generate random string from an empty string");
    std::mt19937 generator(std::random_device{}());
    std::uniform_int_distribution<size_t> idx(0, str.size() - 1);

    return str[idx(generator)];
}

inline
std::string_view
strip_whitespace(std::string_view str_v)
{
    constexpr std::string_view whitespace = " \r\n\t\f\v";

    if (const auto start = str_v.find_first_not_of(whitespace); start != std::string_view::npos)
    {
        str_v.remove_prefix(start);
    }
    else { return ""; }

    if (const auto end = str_v.find_last_not_of(whitespace); end != std::string_view::npos)
    {
        str_v.remove_suffix(str_v.size() - 1 - end);
    }

    return str_v;
}

inline
int
phred33_to_q(unsigned char const qual)
{
    return qual - 33;
}

inline
std::vector<size_t>
compute_z_array(const std::string_view str)
{
    ADS_ASSERT(!str.empty(), "Cannot compute z-array for an empty string");

    std::vector<size_t> z_array(str.length(), 0);
    z_array[0] = str.length();

    for (size_t i = 1; i < str.length(); ++i)
    {
        if (str[i] == str[i - 1])
        {
            z_array[1]++;
        }
        else { break; }
    }

    size_t l = 0;
    size_t r = 0;

    if (z_array[1] > 0) { r = z_array[1], l = 1; }

    for (size_t k = 2; k < str.length(); ++k)
    {
        // case 1
        if (k > r)
        {
            // do explicit character comparison
            for (size_t i = k; i < str.length(); ++i)
            {
                if (str[i] == str[i - k])
                {
                    z_array[k]++;
                }
                else { break; }
            }
            r = k + z_array[k] - 1;
            l = k;
        }
        else
        {
            const size_t beta = r - k + 1;

            // case 2(a)
            if (auto const z_k_prime = z_array[k - l]; z_k_prime < beta)
            {
                z_array[k] = z_k_prime;
            }
            else
            {
                // case 2(b)
                size_t n_matched = 0;
                for (size_t i = r + 1; i < str.length(); ++i)
                {
                    if (str[i] == str[i - k])
                    {
                        n_matched++;
                    }
                    else { break; }
                }
                l = k;
                r = r + n_matched;
                z_array[k] = r - k + 1;
            }
        }
    }

    return z_array;
}

inline
std::unordered_map<unsigned char, std::vector<size_t>>
generate_bad_character_table(const std::string_view str,
                             const std::string_view alphabet)
{
    std::unordered_map<unsigned char, std::vector<size_t>> table{};
    table.reserve(alphabet.length());

    for (size_t i = str.length(); i > 0; --i)
    {
        table[str[i - 1]].push_back(i - 1);
    }

    return table;
}

inline
std::vector<std::vector<size_t>>
generate_dense_bad_character_rule_table(const std::string& pattern,
                                        std::unordered_map<unsigned char, size_t> map)
{
    std::vector<std::vector<size_t>> table;
    table.reserve(pattern.length());
    std::vector<size_t> nxt(map.size(), 0);

    for (size_t i = 0; i < pattern.length(); ++i)
    {
        const auto c = pattern[i];
        ADS_ASSERT(map.contains(c), "character must be from the alphabet");
        table.push_back(nxt);
        nxt[map[c]] = i + 1;
    }

    return table;
}

inline
std::vector<size_t>
compute_n_array(std::string str)
{
    std::ranges::reverse(str);
    auto rev_z_values = compute_z_array(str);
    std::ranges::reverse(rev_z_values);
    return rev_z_values;
}

inline
std::vector<size_t>
compute_big_l_prime(const std::string_view pattern, const std::vector<size_t>& n_array)
{
    const auto n = pattern.length();
    std::vector<size_t> Lprime(n, 0);

    for (size_t j = 0; j < n - 1; ++j)
    {
        auto i = n - n_array[j];
        if (i < n) { Lprime[i] = j + 1; }
    }

    return Lprime;
}

inline
std::vector<size_t>
compute_big_l_array(const std::string_view pattern, const std::vector<size_t>& l_prime)
{
    const auto n = pattern.length();
    std::vector<size_t> l(n, 0);

    l[1] = l_prime[1];

    for (size_t i = 2; i < n; ++i)
    {
        l[i] = std::max(l[i - 1], l_prime[i]);
    }

    return l;
}

inline
std::vector<size_t>
compute_small_l_prime(const std::vector<size_t>& n_array)
{
    const auto n = n_array.size();
    std::vector<size_t> l_prime(n, 0);

    for (size_t i = 0; i < n; ++i)
    {
        // prefix matching a suffix
        if (n_array[i] == i + 1)
        {
            l_prime[n - i - 1] = i + 1;
        }
    }

    for (std::ptrdiff_t i = static_cast<std::ptrdiff_t>(n) - 2; i >= 0; --i)
    {
        // prefix matching a suffix
        if (l_prime[i] == 0)
        {
            l_prime[i] = l_prime[i + 1];
        }
    }

    return l_prime;
}

inline
std::tuple<std::vector<size_t>, std::vector<size_t>, std::vector<size_t>>
compute_good_suffix_table(const std::string& pattern)
{
    auto n_array = compute_n_array(pattern);
    auto big_l_prime = compute_big_l_prime(pattern, n_array);
    auto big_l_array = compute_big_l_array(pattern, big_l_prime);
    auto small_l_prime = compute_small_l_prime(n_array);

    return {big_l_prime, big_l_array, small_l_prime};
}

inline
size_t
good_suffix_mismatch(size_t i,
                     const std::vector<size_t>& big_l_prime,
                     const std::vector<size_t>& small_l_prime)
{
    const auto length = big_l_prime.size();
    ADS_ASSERT(i < length, "i must be less than |L'(i)|");
    if (i == length - 1) { return 0; }

    i += 1;

    if (big_l_prime[i] > 0)
    {
        return length - big_l_prime[i];
    }

    return length - small_l_prime[i];
}

inline
size_t
good_suffix_match(const std::vector<size_t>& small_l_prime)
{
    return small_l_prime.size() - small_l_prime[1];
}

class Boyer_Moore_Preprocessor
{
public:
    explicit Boyer_Moore_Preprocessor(const std::string& pattern, std::string& alphabet)
    {
        for (size_t i = 0; i < alphabet.length(); ++i)
        {
            alphabet_map.emplace(alphabet[i], i);
        }
        auto [_, L, lp] = compute_good_suffix_table(pattern);
        big_l = L;
        small_l_prime = lp;
        bad_character_table = generate_dense_bad_character_rule_table(pattern, alphabet_map);
    }

    size_t bad_character_rule(size_t i, unsigned char c) const
    {
        ADS_ASSERT(alphabet_map.contains(c), "c must be in alphabet");
        ADS_ASSERT(i < bad_character_table.size(), "i must be less than |Bad Character Table|");
        auto const ci = alphabet_map.at(c);
        return i - (bad_character_table[i][ci] - 1);
    }

    [[nodiscard]] size_t good_suffix_rule(size_t i) const
    {
        const auto length = big_l.size();
        ADS_ASSERT(i < length, "i must be less than |L(i)|");
        if (i == length - 1) { return 0; }

        i += 1;
        if (big_l[i] > 0)
        {
            return length - big_l[i];
        }

        return length - small_l_prime[i];
    }

    [[nodiscard]] size_t match_skip() const
    {
        return small_l_prime.size() - small_l_prime[1];
    }

private:
    std::vector<size_t> big_l, small_l_prime;
    std::vector<std::vector<size_t>> bad_character_table;
    std::unordered_map<unsigned char, size_t> alphabet_map;
};

inline
std::vector<size_t>
boyer_moore_search(const std::string& pattern,
                   const Boyer_Moore_Preprocessor& preprocessor,
                   const std::string& text)
{
    // current index
    size_t i = 0;
    std::vector<size_t> occurrences;

    while (i < text.length() - pattern.length() + 1)
    {
        size_t shift = 1;
        bool mismatched = false;

        for (std::ptrdiff_t j = static_cast<std::ptrdiff_t>(pattern.length()) - 1; j >= 0; --j)
        {
            if (pattern[j] != text[i + j])
            {
                auto bad_character_skip = preprocessor.bad_character_rule(j, text[i + j]);
                auto good_suffix_rule_skip = preprocessor.good_suffix_rule(j);
                shift = std::max({bad_character_skip, good_suffix_rule_skip, shift});
                mismatched = true;
                break;
            }
        }

        if (not mismatched)
        {
            occurrences.push_back(i);
            auto good_suffix_rule_skip = preprocessor.match_skip();
            shift = std::max(shift, good_suffix_rule_skip);
        }
        i += shift;
    }
    return occurrences;
}

class Ordered_Kmer_Index
{
public:
    explicit Ordered_Kmer_Index(const std::string& text, const size_t k)
    {
        this->k = k;

        for (size_t i = 0; i < text.length() - k + 1; ++i)
        {
            index.emplace_back(text.substr(i, k), static_cast<int32_t>(i));
        }

        std::ranges::sort(index,
                          [](const auto& a, const auto& b)
                          {
                              return a.first < b.first;
                          });
    }

    [[nodiscard]] std::vector<size_t> query(const std::string& pattern) const
    {
        auto kmer = pattern.substr(0, k);
        // insertion point
        auto const it = std::ranges::lower_bound(index,
                                                 std::pair{kmer, -1},
                                                 [](auto& a, auto& b)
                                                 {
                                                     return a.first < b.first;
                                                 });
        std::vector<size_t> hits{};

        auto i = static_cast<size_t>(std::distance(index.begin(), it));
        while (i < index.size())
        {
            if (index[i].first != kmer) { break; }
            hits.push_back(static_cast<size_t>(index[i].second));
            i += 1;
        }

        return hits;
    }

    [[nodiscard]] size_t get_k() const { return k; }

private:
    std::vector<std::pair<std::string, int32_t>> index{};
    size_t k;
};

inline
std::vector<size_t>
kmer_index_query(const std::string& pattern,
                 const std::string& text,
                 const Ordered_Kmer_Index& index)
{
    auto const k = index.get_k();
    std::vector<size_t> offsets{};

    for (auto i : index.query(pattern))
    {
        if (pattern.substr(k) == text.substr(i + k, pattern.size() - k))
        {
            offsets.push_back(i);
        }
    }

    return offsets;
}

#endif //ADS_UTILS_H
