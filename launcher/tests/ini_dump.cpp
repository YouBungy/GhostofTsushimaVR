// Prints readIni-style JSON for a file (Linux; used to feed the UI test with the real parser's output).
#include "../src/ini.h"
#include "../src/json.h"
#include <fstream>
#include <sstream>
#include <iostream>
int main(int, char **argv) {
    std::ifstream f(argv[1], std::ios::binary); std::stringstream ss; ss << f.rdbuf(); std::string t = ss.str();
    json::Writer w; w.beginObject().kv("id", argv[2]).kv("label", argv[3]).kv("path", argv[4]).kv("exists", true).kv("revision", "rev-" + std::string(argv[2])).key("entries").beginArray();
    for (auto &e : ini::entries(t)) w.beginObject().kv("section", e.section).kv("key", e.key).kv("value", e.value).kv("comment", e.comment).kv("topic", e.topic).kvInt("count", e.count).endObject();
    w.endArray().endObject(); std::cout << w.text();
}
