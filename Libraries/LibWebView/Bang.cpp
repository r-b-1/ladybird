/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <AK/BinarySearch.h>
#include <AK/CharacterTypes.h>
#include <AK/StringBuilder.h>
#include <LibURL/Parser.h>
#include <LibWebView/Bang.h>

namespace WebView {

struct BuiltinBang {
    StringView keyword;
    StringView query_url;
    StringView home_url;
};

static constexpr BuiltinBang builtin_bangs[] {
#include "BangCatalog.inc"
};

static bool is_token_separator(char ch)
{
    return is_ascii_space(static_cast<u8>(ch));
}

static Optional<URL::URL> format_bang(StringView url_template, StringView query, StringView home = {})
{
    if (query.is_empty() && !home.is_empty())
        url_template = home;
    auto contains_query = url_template.contains("%s"sv);
    if (!contains_query && !query.is_empty())
        return {};
    auto scheme_end = url_template.find("://"sv);
    if (!scheme_end.has_value())
        return {};
    auto authority_and_path = url_template.substring_view(*scheme_end + 3);
    size_t authority_length = 0;
    while (authority_length < authority_and_path.length() && !("/?#"sv).contains(authority_and_path[authority_length]))
        ++authority_length;
    auto authority = authority_and_path.substring_view(0, authority_length);
    if (authority.is_empty() || authority.contains("%s"sv) || authority.contains('\\'))
        return {};
    auto encoded_query = URL::percent_encode(query, URL::PercentEncodeSet::Component);
    auto formatted = MUST(MUST(String::from_utf8(url_template)).replace("%s"sv, encoded_query, ReplaceMode::All));
    auto url = URL::Parser::basic_parse(formatted);
    if (!url.has_value() || !url->scheme().is_one_of("https"sv, "http"sv) || url->includes_credentials())
        return {};
    return url;
}

bool has_explicit_bang_token(StringView input)
{
    for (size_t index = 0; index < input.length(); ++index) {
        if (input[index] == '!' && (index == 0 || is_token_separator(input[index - 1])))
            return true;
    }
    return false;
}

Optional<URL::URL> resolve_bang(StringView input, ReadonlySpan<Bang> custom_bangs)
{
    input = input.trim_whitespace();
    // Explicit bangs can occur anywhere in the query. Bare custom aliases can
    // occur only at the beginning so normal searches don't become navigation.
    for (size_t start = 0; start < input.length();) {
        auto end = start;
        while (end < input.length() && !is_token_separator(input[end]))
            ++end;
        auto token = input.substring_view(start, end - start);
        auto explicit_bang = token.starts_with('!');
        if (start == 0 || explicit_bang) {
            auto before = input.substring_view(0, start).trim_whitespace();
            auto after = input.substring_view(end).trim_whitespace();
            StringBuilder query;
            query.append(before);
            if (!before.is_empty() && !after.is_empty())
                query.append(' ');
            query.append(after);
            auto query_string = MUST(query.to_string());
            auto query_view = query_string.bytes_as_string_view();

            for (auto const& bang : custom_bangs) {
                if (token.equals_ignoring_ascii_case(bang.keyword)) {
                    if (auto result = format_bang(bang.url, query_view); result.has_value())
                        return result;
                }
            }

            if (explicit_bang) {
                auto lower_token = MUST(MUST(String::from_utf8(token)).to_lowercase());
                if (auto const* bang = binary_search(ReadonlySpan<BuiltinBang> { builtin_bangs }, lower_token.bytes_as_string_view(), nullptr,
                        [](StringView keyword, BuiltinBang const& entry) { return keyword.compare(entry.keyword); })) {
                    if (auto result = format_bang(bang->query_url, query_view, bang->home_url); result.has_value())
                        return result;
                }
            }
        }

        start = end;
        while (start < input.length() && is_token_separator(input[start]))
            ++start;
    }
    return {};
}

}
