#ifndef JSON_H
#define JSON_H

#include <string>
#include <vector>

// Tiny helpers for writing JSON by hand.
// (The front end reads everything the server sends as JSON.)

// Wraps text in quotes and escapes special characters.
inline std::string jsonText(const std::string& text) {
    std::string out = "\"";
    for (size_t i = 0; i < text.size(); i++) {
        char c = text[i];
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if ((unsigned char)c < 0x20) out += ' ';
        else out += c;
    }
    out += "\"";
    return out;
}

inline std::string jsonNumber(int n) { return std::to_string(n); }

// Short name used when building messages: num(5) -> "5"
inline std::string num(int n) { return std::to_string(n); }

// Distances are whole metres inside the graph; people read km: 5470 -> "5.5"
inline std::string kmText(int metres) {
    int tenths = (metres + 50) / 100;
    return num(tenths / 10) + "." + num(tenths % 10);
}

inline std::string jsonBool(bool b) { return b ? "true" : "false"; }

inline std::string jsonNumberArray(const std::vector<int>& values) {
    std::string out = "[";
    for (size_t i = 0; i < values.size(); i++) {
        if (i > 0) out += ",";
        out += jsonNumber(values[i]);
    }
    return out + "]";
}

#endif
