// Safe ZIP extraction for companion packages (miniz). Rejects absolute paths, drive letters, "..", links and oversize entries.
#pragma once
#include "win.h"
extern "C" {
#include "miniz.h"
}

namespace zip {

inline bool safeName(const std::string &n) {
    if (n.empty() || n.size() > 400) return false;
    if (n[0] == '/' || n[0] == '\\' || n.find(':') != std::string::npos) return false;
    std::string part;
    for (size_t i = 0; i <= n.size(); ++i) {
        char c = i < n.size() ? n[i] : '/';
        if (c == '/' || c == '\\') { if (part == "..") return false; part.clear(); }
        else if ((unsigned char)c < 0x20) return false;
        else part += c;
    }
    return true;
}

// Extracts every file entry of a ZIP held in memory into dest (which must not exist yet). Returns the relative paths ('\\' separated).
inline bool extractData(const std::string &data, const std::wstring &dest, std::vector<std::wstring> &files, std::string &err,
                        unsigned long long maxTotal = 1024ull << 20) {
    mz_zip_archive z; memset(&z, 0, sizeof z);
    if (!mz_zip_reader_init_mem(&z, data.data(), data.size(), 0)) { err = "The download is not a valid ZIP archive."; return false; }
    unsigned long long total = 0; bool ok = true;
    mz_uint n = mz_zip_reader_get_num_files(&z);
    for (mz_uint i = 0; i < n && ok; ++i) {
        mz_zip_archive_file_stat st;
        if (!mz_zip_reader_file_stat(&z, i, &st)) { err = "A damaged archive entry."; ok = false; break; }
        if (st.m_is_directory) continue;
        std::string name = st.m_filename;
        if (!safeName(name)) { err = "The archive contains an unsafe path (" + name + "); nothing was installed."; ok = false; break; }
        // External attributes: reject symbolic links stored by Unix zip tools (S_IFLNK).
        if (((st.m_external_attr >> 16) & 0170000) == 0120000) { err = "The archive contains a link (" + name + "); nothing was installed."; ok = false; break; }
        total += st.m_uncomp_size;
        if (total > maxTotal) { err = "The archive unpacks to more than expected."; ok = false; break; }
        std::wstring rel = win::wide(name); for (auto &c : rel) if (c == L'/') c = L'\\';
        std::wstring out = win::join(dest, rel);
        if (!win::makeDirs(win::parent(out))) { err = "Cannot create the staging folder."; ok = false; break; }
        size_t size = 0;
        void *p = mz_zip_reader_extract_to_heap(&z, i, &size, 0);
        if (!p) { err = "Could not unpack " + name + " (damaged archive)."; ok = false; break; }
        std::string bytes((const char *)p, size); mz_free(p);
        if (!win::writeFileAtomic(out, bytes)) { err = "Cannot write " + name + " to the staging folder."; ok = false; break; }
        files.push_back(rel);
    }
    mz_zip_reader_end(&z);
    return ok;
}

inline bool extract(const std::wstring &zipPath, const std::wstring &dest, std::vector<std::wstring> &files, std::string &err,
                    unsigned long long maxTotal = 1024ull << 20) {
    std::string data;
    if (!win::readFile(zipPath, data)) { err = "Cannot read the downloaded archive."; return false; }
    return extractData(data, dest, files, err, maxTotal);
}

} // namespace zip
