#include "format/format.h"

#include <string>
#include <string_view>

#include "format/impl/format_model.h"
#include "format/impl/format_model_parse.h"
#include "format/impl/format_pretty_printer.h"
#include "format/impl/format_preprocessor_validation.h"

namespace {

enum class LineEndingKind {
    Lf,
    CrLf,
    Cr,
};

std::string_view PlatformLineEnding() {
#ifdef _WIN32
    return "\r\n";
#else
    return "\n";
#endif
}

std::string_view LineEndingText(LineEndingKind kind) {
    switch (kind) {
        case LineEndingKind::Lf:
            return "\n";
        case LineEndingKind::CrLf:
            return "\r\n";
        case LineEndingKind::Cr:
            return "\r";
    }
    return PlatformLineEnding();
}

std::string_view SourceOutputLineEnding(std::string_view text) {
    bool seenLf = false;
    bool seenCrLf = false;
    bool seenCr = false;
    for (size_t index = 0; index < text.size(); ++index) {
        const char ch = text[index];
        if (ch == '\r') {
            if (index + 1 < text.size() && text[index + 1] == '\n') {
                seenCrLf = true;
                ++index;
            } else {
                seenCr = true;
            }
        } else if (ch == '\n') {
            seenLf = true;
        }
    }

    const int styleCount = (seenLf ? 1 : 0) + (seenCrLf ? 1 : 0) + (seenCr ? 1 : 0);
    if (styleCount != 1) {
        return PlatformLineEnding();
    }
    if (seenCrLf) {
        return LineEndingText(LineEndingKind::CrLf);
    }
    if (seenCr) {
        return LineEndingText(LineEndingKind::Cr);
    }
    return LineEndingText(LineEndingKind::Lf);
}

std::string WithLineEndings(std::string text, std::string_view lineEnding) {
    if (lineEnding == "\n" && text.find('\r') == std::string::npos) {
        return text;
    }
    std::string result;
    result.reserve(lineEnding.size() == 1 ? text.size() : text.size() + text.size() / 24);
    for (size_t index = 0; index < text.size(); ++index) {
        const char ch = text[index];
        if (ch == '\r') {
            if (index + 1 < text.size() && text[index + 1] == '\n') {
                ++index;
            }
            result.append(lineEnding);
        } else if (ch == '\n') {
            result.append(lineEnding);
        } else {
            result.push_back(ch);
        }
    }
    return result;
}

}  // namespace

SourceFormatResult FormatSourceText(
    std::string_view text,
    const FormatterConfig& config,
    std::string_view sourcePath,
    bool validate,
    bool lint,
    bool lintOnly
) {
    SourceFormatResult result;
    if (lintOnly && (!lint || !config.lint.Active())) {
        return result;
    }
    FormatModel model = ParseFormatModel(text, config, lint && config.lint.Active() ? &result.lint : nullptr, lintOnly);
    if (!model.parse.ok) {
        result.ok = false;
        result.macroSuggestions = std::move(model.parse.macroSuggestions);
        result.error = model.parse.error.empty() ? "parser setup failed" : model.parse.error;
        return result;
    }
    if (!result.lint.empty()) {
        result.ok = false;
        return result;
    }
    if (lintOnly) {
        return result;
    }
    result.warnings = ValidatePreprocessorPlacement(model);
    result.formatted = WithLineEndings(FormatModelText(config, model, sourcePath), SourceOutputLineEnding(text));
    if (validate) {
        FormatModel verification = ParseFormatModel(result.formatted, config);
        if (!verification.parse.ok) {
            result.ok = false;
            result.error = "validation failed: formatted output does not parse\n" + verification.parse.error;
        } else {
            std::string verified = WithLineEndings(
                FormatModelText(config, verification, sourcePath), SourceOutputLineEnding(result.formatted)
            );
            if (verified != result.formatted) {
                result.ok = false;
                result.error = "validation failed: formatting is not idempotent";
            }
        }
        if (!result.ok) {
            result.formatted.clear();
            return result;
        }
    }
    result.changed = text != result.formatted;
    return result;
}
