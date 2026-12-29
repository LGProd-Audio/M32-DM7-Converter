#pragma once
#include <zlib.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <cmath>
#include <algorithm>
#include <iomanip>
#include <cstring>

struct EQBand {
    std::string type = "PEQ";
    double freq = 1000.0;
    double gain = 0.0;
    double q = 2.0;
};

struct GateData {
    bool on = false;
    double threshold = -60.0;
    double range = 60.0;
    double attack = 1.0;
    double release = 100.0;
};

struct CompData {
    bool on = false;
    double threshold = 0.0;
    double ratio = 3.0;
    double makeup = 0.0;
    double attack = 10.0;
    double release = 100.0;
};

struct SendData {
    bool on = false;
    double levelDb = -100.0;
    bool postFader = true;
};

struct FXSlotData {
    int slot = 1;
    std::string type = "HALL";
    double param1 = 1.8; // Decay / Delay time
    double param2 = 20.0; // Pre-delay / Feedback
};

struct StripData {
    std::string type = "CH";
    int index = 1;
    std::string name = "";
    std::string color = "Blue";
    bool stereoLinked = false;
    double gain = 0.0;
    bool phantom48V = false;
    bool phaseInvert = false;
    bool hpfOn = false;
    double hpfFreq = 80.0;
    double faderDb = -100.0;
    bool mute = false;
    double pan = 0.0;
    int dcaMask = 0;
    int muteGrpMask = 0;
    bool eqOn = false;
    EQBand eq[6];
    GateData gate;
    CompData comp;
    SendData sends[16];
};

struct ShowParseResult {
    std::string sceneName = "Scene";
    std::map<std::string, StripData> strips;
    FXSlotData fx[4];
    int eqActive = 0;
    int dynActive = 0;
    int sendActive = 0;
    int linkCount = 0;
};

inline double m32FloatToDb(double val) {
    if (val <= 0.001) return -100.0;
    if (val >= 0.5) return (val - 0.75) * 40.0;
    if (val >= 0.25) return -10.0 + (val - 0.5) * 80.0;
    return -30.0 + (val - 0.25) * 240.0;
}

inline double dbToM32Float(double db) {
    if (db <= -90.0) return 0.0;
    if (db >= 0.0) return std::min(1.0, 0.75 + (db / 40.0));
    if (db >= -10.0) return 0.75 + (db / 40.0);
    if (db >= -30.0) return 0.5 + ((db + 10.0) / 80.0);
    return std::max(0.0, 0.25 + ((db + 30.0) / 240.0));
}

inline void writeU16LE(std::vector<uint8_t>& b, size_t o, uint16_t v) { if (o+2<=b.size()) { b[o]=v&0xFF; b[o+1]=(v>>8)&0xFF; } }
inline void writeI16LE(std::vector<uint8_t>& b, size_t o, int16_t v) { writeU16LE(b, o, static_cast<uint16_t>(v)); }
inline void writeU32LE(std::vector<uint8_t>& b, size_t o, uint32_t v) { if (o+4<=b.size()) { b[o]=v&0xFF; b[o+1]=(v>>8)&0xFF; b[o+2]=(v>>16)&0xFF; b[o+3]=(v>>24)&0xFF; } }
inline void writeI32LE(std::vector<uint8_t>& b, size_t o, int32_t v) { writeU32LE(b, o, static_cast<uint32_t>(v)); }

inline uint16_t readU16LE(const std::vector<uint8_t>& b, size_t o) { return (o+2<=b.size()) ? (b[o] | (b[o+1]<<8)) : 0; }
inline int16_t readI16LE(const std::vector<uint8_t>& b, size_t o) { return static_cast<int16_t>(readU16LE(b, o)); }
inline uint32_t readU32LE(const std::vector<uint8_t>& b, size_t o) { return (o+4<=b.size()) ? (b[o] | (b[o+1]<<8) | (b[o+2]<<16) | (b[o+3]<<24)) : 0; }
inline int32_t readI32LE(const std::vector<uint8_t>& b, size_t o) { return static_cast<int32_t>(readU32LE(b, o)); }

inline std::vector<std::string> split(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream tokenStream(str);
    while (std::getline(tokenStream, token, delimiter)) tokens.push_back(token);
    return tokens;
}

inline std::string trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (std::string::npos == first) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, (last - first + 1));
}

inline std::string extractM32Name(const std::string& line) {
    size_t q1 = line.find('"');
    size_t q2 = line.find('"', q1 + 1);
    if (q1 != std::string::npos && q2 != std::string::npos) return line.substr(q1 + 1, q2 - q1 - 1);
    auto tokens = split(line, ' ');
    if (tokens.size() >= 2 && tokens[1] != "\"\"" && tokens[1] != "0" && tokens[1] != "1") return tokens[1];
    return "";
}

inline std::string mapM32ColorToYamaha(const std::string& c) {
    if (c.rfind("RD", 0) == 0) return "Red";
    if (c.rfind("GN", 0) == 0) return "Green";
    if (c.rfind("YE", 0) == 0) return "Yellow";
    if (c.rfind("BL", 0) == 0) return "Blue";
    if (c.rfind("MG", 0) == 0) return "Purple";
    if (c.rfind("CY", 0) == 0) return "Cyan";
    if (c.rfind("WH", 0) == 0) return "White";
    return "Blue";
}

inline std::string mapYamahaColorToM32(std::string color) {
    std::transform(color.begin(), color.end(), color.begin(), ::tolower);
    if (color.find("red") != std::string::npos || color.find("orange") != std::string::npos) return "RD";
    if (color.find("green") != std::string::npos) return "GN";
    if (color.find("yellow") != std::string::npos) return "YE";
    if (color.find("blue") != std::string::npos) return "BL";
    if (color.find("purple") != std::string::npos || color.find("magenta") != std::string::npos || color.find("pink") != std::string::npos) return "MG";
    if (color.find("cyan") != std::string::npos) return "CY";
    if (color.find("white") != std::string::npos) return "WH";
    return "BL";
}

inline uint8_t mapEQTypeToDM7Flag(const std::string& t) {
    std::string u = t;
    std::transform(u.begin(), u.end(), u.begin(), ::toupper);
    if (u == "LSHV" || u == "HSHV") return 0x01;
    if (u == "LCUT" || u == "HCUT") return 0x02;
    return 0x00;
}

inline std::string mapDM7FlagToEQType(uint8_t flag, int bandIdx, int totalBands) {
    if (flag == 0x01) return (bandIdx == 0) ? "LShv" : ((bandIdx == totalBands - 1) ? "HShv" : "PEQ");
    if (flag == 0x02) return (bandIdx == 0) ? "LCut" : ((bandIdx == totalBands - 1) ? "HCut" : "PEQ");
    return "PEQ";
}

inline bool decompressZlibAt(const std::vector<uint8_t>& src, size_t offset, std::vector<uint8_t>& outDec, size_t& compressedBytesRead) {
    if (offset >= src.size()) return false;
    z_stream strm{};
    strm.next_in = const_cast<Bytef*>(src.data() + offset);
    strm.avail_in = static_cast<uInt>(src.size() - offset);
    if (inflateInit(&strm) != Z_OK) return false;
    outDec.resize(1024 * 1024);
    strm.next_out = outDec.data();
    strm.avail_out = static_cast<uInt>(outDec.size());
    int ret = inflate(&strm, Z_FINISH);
    if (ret != Z_STREAM_END && ret != Z_OK) { inflateEnd(&strm); return false; }
    outDec.resize(strm.total_out);
    compressedBytesRead = strm.total_in;
    inflateEnd(&strm);
    return true;
}

inline bool compressZlib(const std::vector<uint8_t>& raw, std::vector<uint8_t>& outComp) {
    uLongf bound = compressBound(raw.size());
    outComp.resize(bound);
    if (compress2(outComp.data(), &bound, raw.data(), raw.size(), Z_DEFAULT_COMPRESSION) != Z_OK) return false;
    outComp.resize(bound);
    return true;
}

inline void writeFixedString(std::vector<uint8_t>& buf, size_t offset, size_t maxLen, const std::string& val) {
    if (offset + maxLen > buf.size()) return;
    std::memset(buf.data() + offset, 0, maxLen);
    size_t copyLen = std::min(maxLen - 1, val.size());
    std::memcpy(buf.data() + offset, val.data(), copyLen);
}

inline std::string readFixedString(const std::vector<uint8_t>& buf, size_t offset, size_t maxLen) {
    if (offset + maxLen > buf.size()) return "";
    const char* ptr = reinterpret_cast<const char*>(buf.data() + offset);
    return std::string(ptr, strnlen(ptr, maxLen));
}

inline void writeEQBands(std::vector<uint8_t>& dec, size_t baseOff, size_t onOff, size_t b1Off, int numBands, const StripData& st) {
    if (baseOff + b1Off + numBands * 9 > dec.size()) return;
    dec[baseOff + onOff] = st.eqOn ? 0x01 : 0x00;
    for (int b = 0; b < numBands; ++b) {
        size_t bOff = baseOff + b1Off + b * 9;
        uint32_t fVal = static_cast<uint32_t>(std::round(std::clamp(st.eq[b].freq, 20.0, 20000.0) * 10.0));
        int16_t egVal = static_cast<int16_t>(std::round(std::clamp(st.eq[b].gain, -18.0, 18.0) * 100.0));
        uint16_t qVal = static_cast<uint16_t>(std::round(std::clamp(st.eq[b].q, 0.1, 16.0) * 1000.0));
        writeU32LE(dec, bOff, fVal);
        writeI16LE(dec, bOff + 4, egVal);
        writeU16LE(dec, bOff + 6, qVal);
        dec[bOff + 8] = mapEQTypeToDM7Flag(st.eq[b].type);
    }
}
            for (size_t k = 1; k < tok.size() && k <= 8; ++k) {
                if (tok[k] == "ON") {
                    int bA = static_cast<int>(k * 2 - 1);
                    res.strips["BUS_" + std::to_string(bA)].stereoLinked = true;
                    res.strips["BUS_" + std::to_string(bA + 1)].stereoLinked = true;
                }
            }
            continue;
        }

        auto parts = split(line, '/');
        if (parts.size() < 3) continue;

        if (parts[1] == "fx") {
            int fxIdx = 0; try { fxIdx = std::stoi(parts[2]); } catch (...) {}
            if (fxIdx >= 1 && fxIdx <= 4) {
                res.fx[fxIdx - 1].slot = fxIdx;
                if (line.find("/type ") != std::string::npos) {
                    auto tok = split(line, ' ');
                    if (tok.size() >= 2) res.fx[fxIdx - 1].type = tok[1];
                } else if (line.find("/par ") != std::string::npos) {
                    auto tok = split(line, ' ');
                    if (tok.size() >= 3) {
                        try { res.fx[fxIdx - 1].param1 = std::stod(tok[1]); } catch (...) {}
                        try { res.fx[fxIdx - 1].param2 = std::stod(tok[2]); } catch (...) {}
                    }
                }
            }
            continue;
        }

        std::string sec = parts[1], type = "";
        int idx = 0;
        if (sec == "ch") { type = "CH"; try { idx = std::stoi(parts[2]); } catch (...) {} }
        else if (sec == "auxin") { type = "AUX"; try { idx = std::stoi(parts[2]); } catch (...) {} }
        else if (sec == "bus") { type = "BUS"; try { idx = std::stoi(parts[2]); } catch (...) {} }
        else if (sec == "mtx") { type = "MTX"; try { idx = std::stoi(parts[2]); } catch (...) {} }
        else if (sec == "dca") { type = "DCA"; try { idx = std::stoi(parts[2]); } catch (...) {} }
        else if (sec == "main") { type = "MAIN"; idx = (parts[2].rfind("st", 0) == 0) ? 1 : 2; }

        std::string key = type + "_" + std::to_string(idx);
        if (res.strips.find(key) == res.strips.end()) continue;

        if (line.find("/config") != std::string::npos) {
            std::string name = extractM32Name(line);
            if (!name.empty()) res.strips[key].name = name;
            for (const auto& tok : split(line, ' ')) {
                std::string t = trim(tok);
                if (t.size() >= 2 && (t.rfind("RD",0)==0 || t.rfind("GN",0)==0 || t.rfind("YE",0)==0 ||
                    t.rfind("BL",0)==0 || t.rfind("MG",0)==0 || t.rfind("CY",0)==0 || t.rfind("WH",0)==0)) {
                    res.strips[key].color = mapM32ColorToYamaha(t);
                }
            }
        } else if (line.find("/preamp ") != std::string::npos) {
            auto tok = split(line, ' ');
            if (tok.size() >= 4) {
                try { res.strips[key].gain = std::stod(tok[1]); } catch (...) {}
                res.strips[key].phantom48V = (tok[2] == "ON");
                res.strips[key].phaseInvert = (tok[3] == "ON");
            }
        } else if (line.find("/hpf ") != std::string::npos) {
            auto tok = split(line, ' ');
            if (tok.size() >= 3) {
                res.strips[key].hpfOn = (tok[1] == "ON");
                try { res.strips[key].hpfFreq = std::stod(tok[2]); } catch (...) {}
            }
        } else if (line.find("/gate ") != std::string::npos) {
            auto tok = split(line, ' ');
            if (tok.size() >= 8) {
                res.strips[key].gate.on = (tok[1] == "ON");
                try { res.strips[key].gate.threshold = std::stod(tok[3]); } catch (...) {}
                try { res.strips[key].gate.range = std::stod(tok[4]); } catch (...) {}
                try { res.strips[key].gate.attack = std::stod(tok[5]); } catch (...) {}
                try { res.strips[key].gate.release = std::stod(tok[7]); } catch (...) {}
            }
        } else if (line.find("/dyn ") != std::string::npos) {
            auto tok = split(line, ' ');
            if (tok.size() >= 11) {
                res.strips[key].comp.on = (tok[1] == "ON");
                if (res.strips[key].comp.on) res.dynActive++;
                try { res.strips[key].comp.threshold = std::stod(tok[4]); } catch (...) {}
                try { res.strips[key].comp.ratio = std::stod(tok[5]); } catch (...) {}
                try { res.strips[key].comp.makeup = std::stod(tok[7]); } catch (...) {}
                try { res.strips[key].comp.attack = std::stod(tok[8]); } catch (...) {}
                try { res.strips[key].comp.release = std::stod(tok[10]); } catch (...) {}
            }
        } else if (line.find("/eq ") != std::string::npos) {
            auto tok = split(line, ' ');
            if (tok.size() >= 2) { res.strips[key].eqOn = (tok[1] == "ON"); if (res.strips[key].eqOn) res.eqActive++; }
        } else if (line.find("/eq/") != std::string::npos && parts.size() >= 5) {
            int b = 0; try { b = std::stoi(parts[4]); } catch (...) {}
            if (b >= 1 && b <= 6) {
                auto tok = split(line, ' ');
                if (tok.size() >= 5) {
                    res.strips[key].eq[b-1].type = tok[1];
                    std::string fs = tok[2];
                    size_t kPos = fs.find_first_of("kK");
                    if (kPos != std::string::npos) {
                        fs[kPos] = '.';
                        try { res.strips[key].eq[b-1].freq = std::stod(fs) * 1000.0; } catch (...) {}
                    } else {
                        try { res.strips[key].eq[b-1].freq = std::stod(fs); } catch (...) {}
                    }
                    try { res.strips[key].eq[b-1].gain = std::stod(tok[3]); } catch (...) {}
                    try { res.strips[key].eq[b-1].q = std::stod(tok[4]); } catch (...) {}
                }
            }
        } else if (line.find("/grp ") != std::string::npos) {
            auto tok = split(line, ' ');
            if (tok.size() >= 3) {
                try { res.strips[key].dcaMask = std::stoi(tok[1]); } catch (...) {}
                try { res.strips[key].muteGrpMask = std::stoi(tok[2]); } catch (...) {}
            }
        } else if (line.find("/mix/") != std::string::npos && parts.size() >= 5) {
            int sIdx = 0; try { sIdx = std::stoi(parts[4]); } catch (...) {}
            if (sIdx >= 1 && sIdx <= 16) {
                auto tok = split(line, ' ');
                if (tok.size() >= 3) {
                    res.strips[key].sends[sIdx - 1].on = (tok[1] == "ON");
                    if (res.strips[key].sends[sIdx - 1].on) res.sendActive++;
                    try { res.strips[key].sends[sIdx - 1].levelDb = m32FloatToDb(std::stod(tok[2])); } catch (...) {}
                    if (tok.size() >= 5) res.strips[key].sends[sIdx - 1].postFader = (tok[4] != "PRE" && tok[4] != "IN/LC" && tok[4] != "<-EQ" && tok[4] != "EQ");
                }
            }
        } else if (line.find("/mix ") != std::string::npos) {
            auto tok = split(line, ' ');
            if (tok.size() >= 3) {
                res.strips[key].mute = (tok[1] == "OFF");
                try { res.strips[key].faderDb = m32FloatToDb(std::stod(tok[2])); } catch (...) {}
                if (tok.size() >= 5) { try { res.strips[key].pan = std::stod(tok[4]); } catch (...) {} }
            }
        }
    }
    return res;
}
        double cThr = std::clamp(readI32LE(dec, off + 909) / 100.0, -60.0, 0.0);
        double cMg  = std::clamp(readI32LE(dec, off + 925) / 10.0, 0.0, 24.0);
        outFile << base << "/dyn " << (dec[off + 891] ? "ON" : "OFF") << " COMP PEAK LOG " << cThr << " 3.0 1 " << cMg << " 10.0 10.0 100.0 POST 0 100 OFF\n";

        for (int m = 0; m < 16; ++m) {
            size_t sOff = off + 1316 + m * 7;
            int16_t rawS = readI16LE(dec, sOff + 3);
            double sDb = (rawS <= -30000) ? -100.0 : (rawS / 100.0);
            std::ostringstream ms; ms << std::setw(2) << std::setfill('0') << (m + 1);
            outFile << base << "/mix/" << ms.str() << " " << ((dec[sOff + 6] & 0x01) ? "ON" : "OFF") << " "
                    << std::fixed << std::setprecision(4) << dbToM32Float(sDb) << " +0.0 " << (dec[sOff] ? "POST" : "PRE") << " 0\n";
        }

        int16_t rawF = readI16LE(dec, off + 1768);
        double fDb = (rawF <= -30000) ? -100.0 : (rawF / 100.0);
        double pan = std::clamp(static_cast<int8_t>(dec[off + 1746]) / 0.63, -100.0, 100.0);
        outFile << base << "/mix " << ((dec[off + 1766] & 0x01) ? "ON" : "OFF") << " "
                << std::fixed << std::setprecision(4) << dbToM32Float(fDb) << " ON " << (pan >= 0 ? "+" : "") << std::fixed << std::setprecision(1) << pan << " OFF 0.0000\n";
        outFile << base << "/grp " << static_cast<int>(dec[off + 1752]) << " " << static_cast<int>(dec[off + 1755] & 0x3F) << "\n";
    }

    for (int i = 1; i <= 8; ++i) {
        size_t off = 23070 + (32 + i - 1) * 1785;
        std::ostringstream s; s << std::setw(2) << std::setfill('0') << i;
        outFile << "/auxin/" << s.str() << "/config \"" << readFixedString(dec, off, 64).substr(0, 12) << "\" 1 " << mapYamahaColorToM32(readFixedString(dec, off + 64, 8)) << " 1\n";
    }
    for (int i = 1; i <= 16; ++i) {
        size_t off = 237271 + (i - 1) * 647;
        std::ostringstream s; s << std::setw(2) << std::setfill('0') << i;
        std::string base = "/bus/" + s.str();
        outFile << base << "/config \"" << readFixedString(dec, off, 64).substr(0, 12) << "\" 1 " << mapYamahaColorToM32(readFixedString(dec, off + 64, 8)) << " 1\n";
        exportEQ(base, off, 127, 143, 4);
        int16_t rawF = readI16LE(dec, off + 611);
        double fDb = (rawF <= -30000) ? -100.0 : (rawF / 100.0);
        outFile << base << "/mix " << ((dec[off + 610] & 0x01) ? "ON" : "OFF") << " " << std::fixed << std::setprecision(4) << dbToM32Float(fDb) << " ON +0.0 OFF 0.0000\n";
    }
    for (int i = 1; i <= 6; ++i) {
        size_t off = 268319 + (i - 1) * 518;
        std::ostringstream s; s << std::setw(2) << std::setfill('0') << i;
        std::string base = "/mtx/" + s.str();
        outFile << base << "/config \"" << readFixedString(dec, off, 64).substr(0, 12) << "\" 1 " << mapYamahaColorToM32(readFixedString(dec, off + 64, 8)) << " 1\n";
        exportEQ(base, off, 127, 143, 4);
    }
    for (int i = 1; i <= 8; ++i) {
        size_t off = 277505 + (i - 1) * 88;
        outFile << "/dca/" << i << "/config \"" << readFixedString(dec, off, 64).substr(0, 12) << "\" 1 " << mapYamahaColorToM32(readFixedString(dec, off + 64, 8)) << " 1\n";
    }
    outFile << "/main/st/config \"" << readFixedString(dec, 274533, 64).substr(0, 12) << "\" 1 " << mapYamahaColorToM32(readFixedString(dec, 274533 + 64, 8)) << " 1\n";
    exportEQ("/main/st", 274533, 127, 143, 6);
    outFile << "/main/m/config \"" << readFixedString(dec, 274533 + 2 * 743, 64).substr(0, 12) << "\" 1 " << mapYamahaColorToM32(readFixedString(dec, 274533 + 2 * 743 + 64, 8)) << " 1\n";

    outFile.close();
    return true;
}
