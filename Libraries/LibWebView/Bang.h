/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/Optional.h>
#include <AK/Span.h>
#include <AK/String.h>
#include <LibURL/URL.h>
#include <LibWebView/Export.h>

namespace WebView {

struct Bang {
    String keyword;
    String url;
};

WEBVIEW_API Optional<URL::URL> resolve_bang(StringView input, ReadonlySpan<Bang> custom_bangs = {});
// Suppresses remote suggestions while the user is still entering an explicit bang.
WEBVIEW_API bool has_explicit_bang_token(StringView input);

}
