#import <Cocoa/Cocoa.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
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

struct StripData {
    std::string type = "CH";
    int index = 1;
    std::string name = "";
    std::string color = "Blue";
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

std::vector<std::string> split(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream tokenStream(str);
    while (std::getline(tokenStream, token, delimiter)) tokens.push_back(token);
    return tokens;
}

std::string trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (std::string::npos == first) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, (last - first + 1));
}

std::string extractM32Name(const std::string& line) {
    size_t q1 = line.find('"');
    size_t q2 = line.find('"', q1 + 1);
    if (q1 != std::string::npos && q2 != std::string::npos) return line.substr(q1 + 1, q2 - q1 - 1);
    auto tokens = split(line, ' ');
    if (tokens.size() >= 2 && tokens[1] != "\"\"" && tokens[1] != "0" && tokens[1] != "1") return tokens[1];
    return "";
}

std::string mapM32ColorToYamaha(const std::string& c) {
    if (c.rfind("RD", 0) == 0) return "Red";
    if (c.rfind("GN", 0) == 0) return "Green";
    if (c.rfind("YE", 0) == 0) return "Yellow";
    if (c.rfind("BL", 0) == 0) return "Blue";
    if (c.rfind("MG", 0) == 0) return "Purple";
    if (c.rfind("CY", 0) == 0) return "Cyan";
    if (c.rfind("WH", 0) == 0) return "White";
    return "Blue";
}

std::string mapYamahaColorToM32(std::string color) {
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

uint8_t mapEQTypeToDM7Flag(const std::string& t, int bandIdx) {
    std::string u = t;
    std::transform(u.begin(), u.end(), u.begin(), ::toupper);
    if (u == "LSHV" || u == "HSHV") return 0x01;
    if (u == "LCUT" || u == "HCUT") return 0x02;
    return 0x00; // PEQ / VEQ
}

std::string mapDM7FlagToEQType(uint8_t flag, int bandIdx, int totalBands) {
    if (flag == 0x01) return (bandIdx == 0) ? "LShv" : ((bandIdx == totalBands - 1) ? "HShv" : "PEQ");
    if (flag == 0x02) return (bandIdx == 0) ? "LCut" : ((bandIdx == totalBands - 1) ? "HCut" : "PEQ");
    return "PEQ";
}

bool decompressZlibAt(const std::vector<uint8_t>& src, size_t offset, std::vector<uint8_t>& outDec, size_t& compressedBytesRead) {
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

bool compressZlib(const std::vector<uint8_t>& raw, std::vector<uint8_t>& outComp) {
    uLongf bound = compressBound(raw.size());
    outComp.resize(bound);
    if (compress2(outComp.data(), &bound, raw.data(), raw.size(), Z_DEFAULT_COMPRESSION) != Z_OK) return false;
    outComp.resize(bound);
    return true;
}

void writeFixedString(std::vector<uint8_t>& buf, size_t offset, size_t maxLen, const std::string& val) {
    if (offset + maxLen > buf.size()) return;
    std::memset(buf.data() + offset, 0, maxLen);
    size_t copyLen = std::min(maxLen - 1, val.size());
    std::memcpy(buf.data() + offset, val.data(), copyLen);
}

std::string readFixedString(const std::vector<uint8_t>& buf, size_t offset, size_t maxLen) {
    if (offset + maxLen > buf.size()) return "";
    const char* ptr = reinterpret_cast<const char*>(buf.data() + offset);
    return std::string(ptr, strnlen(ptr, maxLen));
}

void writeEQBands(std::vector<uint8_t>& dec, size_t baseOff, size_t onOff, size_t b1Off, int numBands, const StripData& st) {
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
        dec[bOff + 8] = mapEQTypeToDM7Flag(st.eq[b].type, b);
    }
}

void patchMBDFMemoryBlock(std::vector<uint8_t>& dec, std::map<std::string, StripData>& strips, size_t shift) {
    for (int i = 1; i <= 32; ++i) {
        const auto& st = strips["CH_" + std::to_string(i)];
        size_t off = (23070 + shift) + (i - 1) * 1785;
        writeFixedString(dec, off, 64, st.name);
        writeFixedString(dec, off + 64, 8, st.color);
        if (off + 1785 <= dec.size()) {
            uint8_t flags = dec[off + 101] & ~0x03;
            if (st.phaseInvert) flags |= 0x01;
            if (st.phantom48V)  flags |= 0x02;
            dec[off + 101] = flags;
            writeI16LE(dec, off + 102, static_cast<int16_t>(std::round(std::clamp(st.gain, -6.0, 66.0) * 10.0)));
            dec[off + 124] = st.hpfOn ? 0x01 : 0x00;
            writeU32LE(dec, off + 125, static_cast<uint32_t>(std::round(std::clamp(st.hpfFreq, 20.0, 600.0) * 10.0)));
            writeEQBands(dec, off, 174, 190, 4, st);

            dec[off + 469] = st.gate.on ? 0x01 : 0x00;
            writeI32LE(dec, off + 487, static_cast<int32_t>(std::round(std::clamp(st.gate.threshold, -80.0, 0.0) * 100.0)));
            writeI32LE(dec, off + 495, static_cast<int32_t>(std::round(-std::clamp(st.gate.range, 0.0, 80.0) * 100.0)));
            writeU32LE(dec, off + 499, static_cast<uint32_t>(std::round(std::clamp(st.gate.attack, 0.0, 120.0) * 100.0)));
            writeU32LE(dec, off + 503, static_cast<uint32_t>(std::round(std::clamp(st.gate.release, 5.0, 4000.0) * 100.0)));

            dec[off + 891] = st.comp.on ? 0x01 : 0x00;
            writeI32LE(dec, off + 909, static_cast<int32_t>(std::round(std::clamp(st.comp.threshold, -60.0, 0.0) * 100.0)));
            uint32_t ratIdx = 13;
            if (st.comp.ratio <= 1.2) ratIdx = 1; else if (st.comp.ratio <= 1.5) ratIdx = 4;
            else if (st.comp.ratio <= 2.0) ratIdx = 7; else if (st.comp.ratio <= 3.0) ratIdx = 10;
            else if (st.comp.ratio <= 4.0) ratIdx = 12; else if (st.comp.ratio <= 6.0) ratIdx = 14;
            else if (st.comp.ratio <= 10.0) ratIdx = 16; else ratIdx = 18;
            writeU32LE(dec, off + 913, ratIdx);
            writeU32LE(dec, off + 917, static_cast<uint32_t>(std::round(std::clamp(st.comp.release, 5.0, 4000.0) * 100.0)));
            writeU32LE(dec, off + 921, static_cast<uint32_t>(std::round(std::clamp(st.comp.attack, 0.0, 120.0))));
            writeI32LE(dec, off + 925, static_cast<int32_t>(std::round(std::clamp(st.comp.makeup, 0.0, 24.0) * 10.0)));

            for (int s = 0; s < 16; ++s) {
                size_t sOff = off + 1316 + s * 7;
                dec[sOff] = st.sends[s].postFader ? 0x01 : 0x00;
                int16_t sLvl = (st.sends[s].levelDb <= -90.0) ? -32768 : static_cast<int16_t>(std::round(std::clamp(st.sends[s].levelDb, -138.0, 10.0) * 100.0));
                writeI16LE(dec, sOff + 3, sLvl);
                if (st.sends[s].on) dec[sOff + 6] |= 0x01; else dec[sOff + 6] &= ~0x01;
            }

            dec[off + 1746] = static_cast<uint8_t>(static_cast<int8_t>(std::round(std::clamp(st.pan, -100.0, 100.0) * 0.63)));
            dec[off + 1752] = static_cast<uint8_t>(st.dcaMask & 0xFF);
            dec[off + 1755] = static_cast<uint8_t>(st.muteGrpMask & 0x3F);
            if (st.mute) dec[off + 1766] &= ~0x01; else dec[off + 1766] |= 0x01;
            int16_t fdrVal = (st.faderDb <= -90.0) ? -32768 : static_cast<int16_t>(std::round(std::clamp(st.faderDb, -138.0, 10.0) * 100.0));
            writeI16LE(dec, off + 1768, fdrVal);
        }
    }

    for (int i = 1; i <= 8; ++i) {
        const auto& st = strips["AUX_" + std::to_string(i)];
        size_t off = (23070 + shift) + (32 + i - 1) * 1785;
        writeFixedString(dec, off, 64, st.name);
        writeFixedString(dec, off + 64, 8, st.color);
        if (off + 1785 <= dec.size()) {
            writeEQBands(dec, off, 174, 190, 4, st);
            for (int s = 0; s < 16; ++s) {
                size_t sOff = off + 1316 + s * 7;
                dec[sOff] = st.sends[s].postFader ? 0x01 : 0x00;
                int16_t sLvl = (st.sends[s].levelDb <= -90.0) ? -32768 : static_cast<int16_t>(std::round(std::clamp(st.sends[s].levelDb, -138.0, 10.0) * 100.0));
                writeI16LE(dec, sOff + 3, sLvl);
                if (st.sends[s].on) dec[sOff + 6] |= 0x01; else dec[sOff + 6] &= ~0x01;
            }
            if (st.mute) dec[off + 1766] &= ~0x01; else dec[off + 1766] |= 0x01;
            int16_t fdrVal = (st.faderDb <= -90.0) ? -32768 : static_cast<int16_t>(std::round(std::clamp(st.faderDb, -138.0, 10.0) * 100.0));
            writeI16LE(dec, off + 1768, fdrVal);
        }
    }

    for (int i = 1; i <= 16; ++i) {
        const auto& st = strips["BUS_" + std::to_string(i)];
        size_t off = (237271 + shift) + (i - 1) * 647;
        writeFixedString(dec, off, 64, st.name);
        writeFixedString(dec, off + 64, 8, st.color);
        writeEQBands(dec, off, 127, 143, 4, st);
        if (off + 647 <= dec.size()) {
            for (int m = 0; m < 6; ++m) {
                size_t mOff = off + 506 + m * 7;
                dec[mOff] = st.sends[m].postFader ? 0x01 : 0x00;
                int16_t mLvl = (st.sends[m].levelDb <= -90.0) ? -32768 : static_cast<int16_t>(std::round(std::clamp(st.sends[m].levelDb, -138.0, 10.0) * 100.0));
                writeI16LE(dec, mOff + 3, mLvl);
                if (st.sends[m].on) dec[mOff + 6] |= 0x01; else dec[mOff + 6] &= ~0x01;
            }
            if (st.mute) dec[off + 610] &= ~0x01; else dec[off + 610] |= 0x01;
            int16_t fdrVal = (st.faderDb <= -90.0) ? -32768 : static_cast<int16_t>(std::round(std::clamp(st.faderDb, -138.0, 10.0) * 100.0));
            writeI16LE(dec, off + 611, fdrVal);
        }
    }

    for (int i = 1; i <= 6; ++i) {
        const auto& st = strips["MTX_" + std::to_string(i)];
        size_t off = (268319 + shift) + (i - 1) * 518;
        writeFixedString(dec, off, 64, st.name);
        writeFixedString(dec, off + 64, 8, st.color);
        writeEQBands(dec, off, 127, 143, 4, st);
    }

    writeFixedString(dec, 274533 + shift, 64, strips["MAIN_1"].name);
    writeFixedString(dec, 274533 + shift + 64, 8, strips["MAIN_1"].color);
    writeEQBands(dec, 274533 + shift, 127, 143, 6, strips["MAIN_1"]);

    writeFixedString(dec, 274533 + shift + 743, 64, strips["MAIN_1"].name);
    writeFixedString(dec, 274533 + shift + 743 + 64, 8, strips["MAIN_1"].color);
    writeEQBands(dec, 274533 + shift + 743, 127, 143, 6, strips["MAIN_1"]);

    writeFixedString(dec, 274533 + shift + 2 * 743, 64, strips["MAIN_2"].name);
    writeFixedString(dec, 274533 + shift + 2 * 743 + 64, 8, strips["MAIN_2"].color);
    writeEQBands(dec, 274533 + shift + 2 * 743, 127, 143, 6, strips["MAIN_2"]);

    // Main LR & Mono Fader/Mute
    auto writeMainFdr = [&](size_t mOff, const StripData& st) {
        if (mOff + 743 <= dec.size()) {
            if (st.mute) dec[mOff + 706] &= ~0x01; else dec[mOff + 706] |= 0x01;
            int16_t fVal = (st.faderDb <= -90.0) ? -32768 : static_cast<int16_t>(std::round(std::clamp(st.faderDb, -138.0, 10.0) * 100.0));
            writeI16LE(dec, mOff + 707, fVal);
        }
    };
    writeMainFdr(274533 + shift, strips["MAIN_1"]);
    writeMainFdr(274533 + shift + 743, strips["MAIN_1"]);
    writeMainFdr(274533 + shift + 2 * 743, strips["MAIN_2"]);

    // DCA 1..8 Noms, Couleurs, Faders & Mutes
    for (int i = 1; i <= 8; ++i) {
        const auto& st = strips["DCA_" + std::to_string(i)];
        size_t off = (277505 + shift) + (i - 1) * 88;
        writeFixedString(dec, off, 64, st.name);
        writeFixedString(dec, off + 64, 8, st.color);
        if (off + 88 <= dec.size()) {
            if (st.mute) dec[off + 80] &= ~0x01; else dec[off + 80] |= 0x01;
            int16_t fVal = (st.faderDb <= -90.0) ? -32768 : static_cast<int16_t>(std::round(std::clamp(st.faderDb, -138.0, 10.0) * 100.0));
            writeI16LE(dec, off + 81, fVal);
        }
    }
}

bool convertM32ToDM7(const std::string& inputPath, const std::string& outputPath, const std::string& templateDm7Path) {
    std::ifstream inFile(inputPath);
    if (!inFile.is_open()) return false;

    std::map<std::string, StripData> strips;
    auto initStrip = [&](const std::string& type, int idx, const std::string& defName) {
        StripData st; st.type = type; st.index = idx; st.name = defName;
        strips[type + "_" + std::to_string(idx)] = st;
    };

    for (int i = 1; i <= 32; ++i) initStrip("CH", i, "CH " + std::to_string(i));
    for (int i = 1; i <= 8; ++i)  initStrip("AUX", i, "Aux " + std::to_string(i));
    for (int i = 1; i <= 16; ++i) initStrip("BUS", i, "Bus " + std::to_string(i));
    for (int i = 1; i <= 6; ++i)  initStrip("MTX", i, "Mtx " + std::to_string(i));
    for (int i = 1; i <= 8; ++i)  initStrip("DCA", i, "DCA " + std::to_string(i));
    initStrip("MAIN", 1, "Main LR");
    initStrip("MAIN", 2, "Mono/C");

    std::string line;
    int eqActiveCount = 0, dynActiveCount = 0, sendActiveCount = 0;

    while (std::getline(inFile, line)) {
        line = trim(line);
        if (line.empty() || line[0] != '/') continue;
        auto parts = split(line, '/');
        if (parts.size() < 3) continue;

        std::string sec = parts[1], type = "";
        int idx = 0;
        if (sec == "ch") { type = "CH"; try { idx = std::stoi(parts[2]); } catch (...) {} }
        else if (sec == "auxin") { type = "AUX"; try { idx = std::stoi(parts[2]); } catch (...) {} }
        else if (sec == "bus") { type = "BUS"; try { idx = std::stoi(parts[2]); } catch (...) {} }
        else if (sec == "mtx") { type = "MTX"; try { idx = std::stoi(parts[2]); } catch (...) {} }
        else if (sec == "dca") { type = "DCA"; try { idx = std::stoi(parts[2]); } catch (...) {} }
        else if (sec == "main") { type = "MAIN"; idx = (parts[2].rfind("st", 0) == 0) ? 1 : 2; }

        std::string key = type + "_" + std::to_string(idx);
        if (strips.find(key) == strips.end()) continue;

        if (line.find("/config") != std::string::npos) {
            std::string name = extractM32Name(line);
            if (!name.empty()) strips[key].name = name;
            for (const auto& tok : split(line, ' ')) {
                std::string t = trim(tok);
                if (t.size() >= 2 && (t.rfind("RD",0)==0 || t.rfind("GN",0)==0 || t.rfind("YE",0)==0 ||
                    t.rfind("BL",0)==0 || t.rfind("MG",0)==0 || t.rfind("CY",0)==0 || t.rfind("WH",0)==0)) {
                    strips[key].color = mapM32ColorToYamaha(t);
                }
            }
        } else if (line.find("/preamp ") != std::string::npos) {
            auto tok = split(line, ' ');
            if (tok.size() >= 4) {
                try { strips[key].gain = std::stod(tok[1]); } catch (...) {}
                strips[key].phantom48V = (tok[2] == "ON");
                strips[key].phaseInvert = (tok[3] == "ON");
            }
        } else if (line.find("/hpf ") != std::string::npos) {
            auto tok = split(line, ' ');
            if (tok.size() >= 3) {
                strips[key].hpfOn = (tok[1] == "ON");
                try { strips[key].hpfFreq = std::stod(tok[2]); } catch (...) {}
            }
        } else if (line.find("/gate ") != std::string::npos) {
            auto tok = split(line, ' ');
            if (tok.size() >= 8) {
                strips[key].gate.on = (tok[1] == "ON");
                try { strips[key].gate.threshold = std::stod(tok[3]); } catch (...) {}
                try { strips[key].gate.range = std::stod(tok[4]); } catch (...) {}
                try { strips[key].gate.attack = std::stod(tok[5]); } catch (...) {}
                try { strips[key].gate.release = std::stod(tok[7]); } catch (...) {}
            }
        } else if (line.find("/dyn ") != std::string::npos) {
            auto tok = split(line, ' ');
            if (tok.size() >= 11) {
                strips[key].comp.on = (tok[1] == "ON");
                if (strips[key].comp.on) dynActiveCount++;
                try { strips[key].comp.threshold = std::stod(tok[4]); } catch (...) {}
                try { strips[key].comp.ratio = std::stod(tok[5]); } catch (...) {}
                try { strips[key].comp.makeup = std::stod(tok[7]); } catch (...) {}
                try { strips[key].comp.attack = std::stod(tok[8]); } catch (...) {}
                try { strips[key].comp.release = std::stod(tok[10]); } catch (...) {}
            }
        }
        else if (line.find("/eq ") != std::string::npos) {
            auto tok = split(line, ' ');
            if (tok.size() >= 2) { strips[key].eqOn = (tok[1] == "ON"); if (strips[key].eqOn) eqActiveCount++; }
        } else if (line.find("/eq/") != std::string::npos && parts.size() >= 5) {
            int b = 0; try { b = std::stoi(parts[4]); } catch (...) {}
            if (b >= 1 && b <= 6) {
                auto tok = split(line, ' ');
                if (tok.size() >= 5) {
                    strips[key].eq[b-1].type = tok[1];
                    std::string fs = tok[2];
                    size_t kPos = fs.find_first_of("kK");
                    if (kPos != std::string::npos) {
                        fs[kPos] = '.';
                        try { strips[key].eq[b-1].freq = std::stod(fs) * 1000.0; } catch (...) {}
                    } else {
                        try { strips[key].eq[b-1].freq = std::stod(fs); } catch (...) {}
                    }
                    try { strips[key].eq[b-1].gain = std::stod(tok[3]); } catch (...) {}
                    try { strips[key].eq[b-1].q = std::stod(tok[4]); } catch (...) {}
                }
            }
        } else if (line.find("/grp ") != std::string::npos) {
            auto tok = split(line, ' ');
            if (tok.size() >= 3) {
                try { strips[key].dcaMask = std::stoi(tok[1]); } catch (...) {}
                try { strips[key].muteGrpMask = std::stoi(tok[2]); } catch (...) {}
            }
        } else if (line.find("/mix/") != std::string::npos && parts.size() >= 5) {
            int sIdx = 0; try { sIdx = std::stoi(parts[4]); } catch (...) {}
            if (sIdx >= 1 && sIdx <= 16) {
                auto tok = split(line, ' ');
                if (tok.size() >= 3) {
                    strips[key].sends[sIdx - 1].on = (tok[1] == "ON");
                    if (strips[key].sends[sIdx - 1].on) sendActiveCount++;
                    try { strips[key].sends[sIdx - 1].levelDb = m32FloatToDb(std::stod(tok[2])); } catch (...) {}
                    if (tok.size() >= 5) strips[key].sends[sIdx - 1].postFader = (tok[4] != "PRE" && tok[4] != "IN/LC" && tok[4] != "<-EQ" && tok[4] != "EQ");
                }
            }
        } else if (line.find("/mix ") != std::string::npos) {
            auto tok = split(line, ' ');
            if (tok.size() >= 3) {
                strips[key].mute = (tok[1] == "OFF");
                try { strips[key].faderDb = m32FloatToDb(std::stod(tok[2])); } catch (...) {}
                if (tok.size() >= 5) { try { strips[key].pan = std::stod(tok[4]); } catch (...) {} }
            }
        }
    }
    inFile.close();

    std::ifstream tplFile(templateDm7Path, std::ios::binary);
    if (!tplFile.is_open()) return false;
    std::vector<uint8_t> fileData((std::istreambuf_iterator<char>(tplFile)), std::istreambuf_iterator<char>());
    tplFile.close();

    struct ZlibChunk { size_t offset; size_t origCompSize; std::vector<uint8_t> newCompData; };
    std::vector<ZlibChunk> chunks;

    for (size_t pos = 0; pos + 2 < fileData.size(); ++pos) {
        if (fileData[pos] == 0x78 && (fileData[pos+1] == 0x9c || fileData[pos+1] == 0xda || fileData[pos+1] == 0x01)) {
            std::vector<uint8_t> dec;
            size_t compRead = 0;
            if (decompressZlibAt(fileData, pos, dec, compRead)) {
                if (dec.size() == 402756 || dec.size() == 401516) {
                    size_t shift = (dec.size() == 401516) ? 23552 : 0;
                    patchMBDFMemoryBlock(dec, strips, shift);
                    std::vector<uint8_t> reComp;
                    if (compressZlib(dec, reComp)) chunks.push_back({pos, compRead, reComp});
                }
                pos += compRead - 1;
            }
        }
    }
    if (chunks.empty()) return false;

    std::vector<uint8_t> outBuf;
    size_t cursor = 0;
    for (const auto& chk : chunks) {
        outBuf.insert(outBuf.end(), fileData.begin() + cursor, fileData.begin() + chk.offset);
        uint32_t newSz = static_cast<uint32_t>(chk.newCompData.size());
        uint32_t oldSz = static_cast<uint32_t>(chk.origCompSize);
        for (size_t back = 4; back <= 84 && back <= outBuf.size(); ++back) {
            size_t p = outBuf.size() - back;
            uint32_t valBE = (outBuf[p] << 24) | (outBuf[p+1] << 16) | (outBuf[p+2] << 8) | outBuf[p+3];
            if (valBE == oldSz) {
                outBuf[p] = (newSz >> 24) & 0xFF; outBuf[p+1] = (newSz >> 16) & 0xFF;
                outBuf[p+2] = (newSz >> 8) & 0xFF; outBuf[p+3] = newSz & 0xFF;
                break;
            }
        }
        outBuf.insert(outBuf.end(), chk.newCompData.begin(), chk.newCompData.end());
        size_t pad = (4 - (chk.newCompData.size() % 4)) % 4;
        for (size_t z = 0; z < pad; ++z) outBuf.push_back(0x00);
        size_t origPad = (4 - (chk.origCompSize % 4)) % 4;
        cursor = chk.offset + chk.origCompSize + origPad;
    }
    outBuf.insert(outBuf.end(), fileData.begin() + cursor, fileData.end());

    if (std::ifstream(outputPath).good()) {
        std::rename(outputPath.c_str(), (outputPath + ".bak").c_str());
    }
    std::ofstream outFile(outputPath, std::ios::binary);
    if (!outFile.is_open()) return false;
    outFile.write(reinterpret_cast<const char*>(outBuf.data()), outBuf.size());
    outFile.close();

    std::ofstream logFile(outputPath + "_Rapport.txt");
    if (logFile.is_open()) {
        logFile << "=== RAPPORT DE CONVERSION MIDAS M32 -> YAMAHA DM7 (v7.0) ===\n";
        logFile << "Source : " << inputPath << "\nDestination : " << outputPath << "\n";
        logFile << "Blocs MBDF mis a jour : " << chunks.size() << "\n";
        logFile << "EQ actives : " << eqActiveCount << " | Compresseurs actifs : " << dynActiveCount << " | Envois Bus actifs : " << sendActiveCount << "\n\n";
        for (int i = 1; i <= 32; ++i) {
            const auto& st = strips["CH_" + std::to_string(i)];
            logFile << "CH " << std::setw(2) << i << " : \"" << st.name << "\" (" << st.color << ") | Gain: " << st.gain << " dB | 48V: " << (st.phantom48V?"ON":"OFF")
                    << " | HPF: " << (st.hpfOn?"ON":"OFF") << " (" << st.hpfFreq << "Hz) | EQ: " << (st.eqOn?"ON":"OFF")
                    << " | Comp: " << (st.comp.on?"ON":"OFF") << " | Fader: " << st.faderDb << " dB\n";
        }
        logFile.close();
    }
    return true;
}

bool convertDM7ToM32(const std::string& inputPath, const std::string& outputPath) {
    std::ifstream inFile(inputPath, std::ios::binary);
    if (!inFile.is_open()) return false;
    std::vector<uint8_t> fileData((std::istreambuf_iterator<char>(inFile)), std::istreambuf_iterator<char>());
    inFile.close();

    std::vector<uint8_t> dec;
    bool foundCurrent = false;
    for (size_t pos = 0; pos + 2 < fileData.size(); ++pos) {
        if (fileData[pos] == 0x78 && (fileData[pos+1] == 0x9c || fileData[pos+1] == 0xda || fileData[pos+1] == 0x01)) {
            size_t compRead = 0;
            if (decompressZlibAt(fileData, pos, dec, compRead) && dec.size() == 402756) { foundCurrent = true; break; }
        }
    }
    if (!foundCurrent) return false;

    std::ofstream outFile(outputPath);
    if (!outFile.is_open()) return false;
    outFile << "#2.7# \"Converted_From_DM7\" 0 0 0 0 1\n";

    auto exportEQ = [&](const std::string& baseOsc, size_t off, size_t onOff, size_t b1Off, int numBands) {
        outFile << baseOsc << "/eq " << (dec[off + onOff] ? "ON" : "OFF") << "\n";
        for (int b = 0; b < numBands; ++b) {
            size_t bOff = off + b1Off + b * 9;
            double freq = std::clamp(readU32LE(dec, bOff) / 10.0, 20.0, 20000.0);
            double gain = std::clamp(readI16LE(dec, bOff + 4) / 100.0, -15.0, 15.0);
            double q = std::clamp(readU16LE(dec, bOff + 6) / 1000.0, 0.3, 10.0);
            std::string eqT = mapDM7FlagToEQType(dec[bOff + 8], b, numBands);
            outFile << baseOsc << "/eq/" << (b + 1) << " " << eqT << " "
                    << std::fixed << std::setprecision(1) << freq << " "
                    << (gain >= 0 ? "+" : "") << std::fixed << std::setprecision(2) << gain << " "
                    << std::fixed << std::setprecision(1) << q << "\n";
        }
    };

    for (int i = 1; i <= 32; ++i) {
        size_t off = 23070 + (i - 1) * 1785;
        std::ostringstream s; s << std::setw(2) << std::setfill('0') << i;
        std::string base = "/ch/" + s.str();
        outFile << base << "/config \"" << readFixedString(dec, off, 64).substr(0, 12) << "\" 1 " << mapYamahaColorToM32(readFixedString(dec, off + 64, 8)) << " 1\n";
        double gain = std::clamp(readI16LE(dec, off + 102) / 10.0, -12.0, 60.0);
        outFile << base << "/preamp " << (gain >= 0 ? "+" : "") << std::fixed << std::setprecision(1) << gain << " "
                << ((dec[off + 101] & 0x02) ? "ON" : "OFF") << " " << ((dec[off + 101] & 0x01) ? "ON" : "OFF") << "\n";
        double hpfFreq = std::clamp(readU32LE(dec, off + 125) / 10.0, 20.0, 400.0);
        outFile << base << "/preamp/hpf " << (dec[off + 124] ? "ON" : "OFF") << " " << std::fixed << std::setprecision(1) << hpfFreq << "\n";
        exportEQ(base, off, 174, 190, 4);

        double gThr = std::clamp(readI32LE(dec, off + 487) / 100.0, -80.0, 0.0);
        double gRng = std::clamp(-readI32LE(dec, off + 495) / 100.0, 3.0, 60.0);
        outFile << base << "/gate " << (dec[off + 469] ? "ON" : "OFF") << " GATE " << gThr << " " << gRng << " 1.0 10.0 100.0 0\n";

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

@interface DropZoneView : NSView
@property (assign) id delegateTarget;
@end

@implementation DropZoneView
- (instancetype)initWithFrame:(NSRect)frame {
    self = [super initWithFrame:frame];
    if (self) { [self registerForDraggedTypes:@[NSPasteboardTypeFileURL]]; }
    return self;
}
- (NSDragOperation)draggingEntered:(id<NSDraggingInfo>)sender { return NSDragOperationCopy; }
- (BOOL)performDragOperation:(id<NSDraggingInfo>)sender {
    NSPasteboard *pb = [sender draggingPasteboard];
    NSArray<NSURL *> *urls = [pb readObjectsForClasses:@[[NSURL class]] options:@{NSPasteboardURLReadingFileURLsOnlyKey: @YES}];
    if (urls.count > 0 && [self.delegateTarget respondsToSelector:@selector(handleDroppedURLs:)]) {
        [self.delegateTarget performSelector:@selector(handleDroppedURLs:) withObject:urls];
        return YES;
    }
    return NO;
}
@end

@interface AppDelegate : NSObject <NSApplicationDelegate>
@property (strong) NSWindow *window;
@property (strong) NSTextField *inputPathField;
@property (strong) NSTextField *templatePathField;
@property (strong) NSTextField *outputPathField;
@property (strong) NSTextField *directionLabel;
@property (strong) NSTextField *statusLabel;
@property (strong) NSButton *convertButton;
@property (copy) NSString *detectedDirection;
@property (strong) NSArray<NSURL *> *batchURLs;
@end

@implementation AppDelegate

- (void)showAboutPanel:(id)sender {
    NSAlert *alert = [[NSAlert alloc] init];
    alert.messageText = @"M32 DM7 Converter — Version 9.0 Master";
    alert.informativeText = @"Convertisseur bidirectionnel Midas M32-Edit <-> Yamaha DM7 Editor\n\n"
                            @"Développé par : LGProd-Audio\n"
                            @"Date : Décembre 2026\n"
                            @"GitHub : https://github.com/LGProd-Audio\n"
                            @"Licence : GNU General Public License v3 (GNU GPLv3)\n"
                            @"Ce programme est un logiciel libre redistribuable et modifiable selon les termes de la licence GNU GPLv3.";
    [alert addButtonWithTitle:@"Fermer"];
    [alert addButtonWithTitle:@"Ouvrir GitHub"];
    if ([alert runModal] == NSAlertSecondButtonReturn) {
        [[NSWorkspace sharedWorkspace] openURL:[NSURL URLWithString:@"https://github.com/LGProd-Audio"]];
    }
}

- (void)setupMainMenu {
    NSMenu *mainMenu = [[NSMenu alloc] init];
    NSMenuItem *appMenuItem = [[NSMenuItem alloc] init];
    [mainMenu addItem:appMenuItem];
    [NSApp setMainMenu:mainMenu];
    NSMenu *appMenu = [[NSMenu alloc] init];
    NSMenuItem *aboutMenuItem = [[NSMenuItem alloc] initWithTitle:@"À propos de M32 DM7 Converter" action:@selector(showAboutPanel:) keyEquivalent:@""];
    [appMenu addItem:aboutMenuItem];
    [appMenu addItem:[NSMenuItem separatorItem]];
    NSMenuItem *quitMenuItem = [[NSMenuItem alloc] initWithTitle:@"Quitter M32 DM7 Converter" action:@selector(terminate:) keyEquivalent:@"q"];
    [appMenu addItem:quitMenuItem];
    [appMenuItem setSubmenu:appMenu];
}

- (void)applicationDidFinishLaunching:(NSNotification *)notification {
    [self setupMainMenu];

    NSRect frame = NSMakeRect(0, 0, 600, 330);
    self.window = [[NSWindow alloc] initWithContentRect:frame
                                              styleMask:(NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable)
                                                backing:NSBackingStoreBuffered
                                                  defer:NO];
    [self.window setTitle:@"Convertisseur Midas M32-Edit <-> Yamaha DM7 Editor (v9.0 Master — Licence GNU GPLv3)"];
    [self.window center];

    DropZoneView *dv = [[DropZoneView alloc] initWithFrame:frame];
    dv.delegateTarget = self;
    [self.window setContentView:dv];

    NSTextField *header = [NSTextField labelWithString:@"1. Fichier(s) ou dossier (.scn / .dm7f) — Glissez-deposez ici ou cliquez sur Ouvrir :"];
    header.frame = NSMakeRect(20, 285, 560, 20);
    header.font = [NSFont boldSystemFontOfSize:13];
    [dv addSubview:header];

    self.inputPathField = [[NSTextField alloc] initWithFrame:NSMakeRect(20, 250, 440, 24)];
    self.inputPathField.placeholderString = @"Glissez un fichier .scn, .dm7f ou un dossier complet...";
    self.inputPathField.editable = NO;
    [dv addSubview:self.inputPathField];

    NSButton *browseInputBtn = [NSButton buttonWithTitle:@"Ouvrir..." target:self action:@selector(selectInputFile:)];
    browseInputBtn.frame = NSMakeRect(470, 247, 110, 30);
    [dv addSubview:browseInputBtn];

    NSTextField *tplHeader = [NSTextField labelWithString:@"2. Fichier modele Yamaha DM7 (base.dm7f, requis pour M32 -> DM7) :"];
    tplHeader.frame = NSMakeRect(20, 215, 560, 20);
    tplHeader.font = [NSFont systemFontOfSize:12];
    [dv addSubview:tplHeader];

    self.templatePathField = [[NSTextField alloc] initWithFrame:NSMakeRect(20, 182, 440, 24)];
    NSString *bundledBase = [[NSBundle mainBundle] pathForResource:@"base" ofType:@"dm7f"];
    NSString *desktopBase = [NSHomeDirectory() stringByAppendingPathComponent:@"Desktop/base.dm7f"];
    if ([[NSFileManager defaultManager] fileExistsAtPath:desktopBase]) self.templatePathField.stringValue = desktopBase;
    else if (bundledBase) self.templatePathField.stringValue = bundledBase;
    self.templatePathField.placeholderString = @"Fichier modele base.dm7f...";
    [dv addSubview:self.templatePathField];

    NSButton *browseTplBtn = [NSButton buttonWithTitle:@"Modele..." target:self action:@selector(selectTemplateFile:)];
    browseTplBtn.frame = NSMakeRect(470, 179, 110, 30);
    [dv addSubview:browseTplBtn];

    self.directionLabel = [NSTextField labelWithString:@"Mode : En attente d'un fichier ou dossier source"];
    self.directionLabel.frame = NSMakeRect(20, 148, 560, 20);
    self.directionLabel.textColor = [NSColor secondaryLabelColor];
    [dv addSubview:self.directionLabel];

    self.outputPathField = [[NSTextField alloc] initWithFrame:NSMakeRect(20, 112, 440, 24)];
    self.outputPathField.placeholderString = @"Destination (automatique en mode lot / batch)...";
    self.outputPathField.editable = YES;
    [dv addSubview:self.outputPathField];

    NSButton *browseOutputBtn = [NSButton buttonWithTitle:@"Enregistrer sous..." target:self action:@selector(selectOutputFile:)];
    browseOutputBtn.frame = NSMakeRect(470, 109, 110, 30);
    [dv addSubview:browseOutputBtn];

    self.convertButton = [NSButton buttonWithTitle:@"Convertir + Rapport" target:self action:@selector(runConversion:)];
    self.convertButton.frame = NSMakeRect(150, 52, 200, 36);
    self.convertButton.bezelStyle = NSBezelStyleRounded;
    self.convertButton.keyEquivalent = @"\r";
    self.convertButton.enabled = NO;
    [dv addSubview:self.convertButton];

    NSButton *aboutButton = [NSButton buttonWithTitle:@"À propos" target:self action:@selector(showAboutPanel:)];
    aboutButton.frame = NSMakeRect(365, 52, 100, 36);
    aboutButton.bezelStyle = NSBezelStyleRounded;
    [dv addSubview:aboutButton];

    NSButton *quitButton = [NSButton buttonWithTitle:@"Quitter" target:NSApp action:@selector(terminate:)];
    quitButton.frame = NSMakeRect(480, 52, 100, 36);
    quitButton.bezelStyle = NSBezelStyleRounded;
    [dv addSubview:quitButton];

    self.statusLabel = [NSTextField labelWithString:@""];
    self.statusLabel.frame = NSMakeRect(20, 16, 560, 22);
    self.statusLabel.alignment = NSTextAlignmentCenter;
    [dv addSubview:self.statusLabel];

    [self.window makeKeyAndOrderFront:nil];
    [NSApp activateIgnoringOtherApps:YES];
}

- (void)application:(NSApplication *)sender openFiles:(NSArray<NSString *> *)filenames {
    NSMutableArray<NSURL *> *urls = [NSMutableArray array];
    for (NSString *f in filenames) [urls addObject:[NSURL fileURLWithPath:f]];
    [self handleDroppedURLs:urls];
}

- (void)handleDroppedURLs:(NSArray<NSURL *> *)urls {
    NSMutableArray<NSURL *> *validFiles = [NSMutableArray array];
    NSFileManager *fm = [NSFileManager defaultManager];

    for (NSURL *u in urls) {
        BOOL isDir = NO;
        if ([fm fileExistsAtPath:u.path isDirectory:&isDir] && isDir) {
            NSArray *items = [fm contentsOfDirectoryAtURL:u includingPropertiesForKeys:nil options:NSDirectoryEnumerationSkipsHiddenFiles error:nil];
            for (NSURL *sub in items) {
                NSString *e = sub.pathExtension.lowercaseString;
                if ([e isEqualToString:@"scn"] || [e isEqualToString:@"dm7f"]) [validFiles addObject:sub];
            }
        } else {
            NSString *e = u.pathExtension.lowercaseString;
            if ([e isEqualToString:@"scn"] || [e isEqualToString:@"dm7f"]) [validFiles addObject:u];
        }
    }

    if (validFiles.count == 0) {
        self.directionLabel.stringValue = @"Aucun fichier .scn ou .dm7f valide detecte.";
        self.directionLabel.textColor = [NSColor systemRedColor];
        self.convertButton.enabled = NO;
        return;
    }

    self.batchURLs = validFiles;
    if (validFiles.count == 1) {
        NSURL *url = validFiles.firstObject;
        self.inputPathField.stringValue = url.path;
        NSString *ext = url.pathExtension.lowercaseString;
        NSString *basePath = [url.path stringByDeletingPathExtension];
        if ([ext isEqualToString:@"scn"]) {
            self.detectedDirection = @"M32_TO_DM7";
            self.directionLabel.stringValue = @"Sens : Midas M32 (.scn) -> Yamaha DM7 (.dm7f complet + Rapport)";
            self.directionLabel.textColor = [NSColor systemBlueColor];
            self.outputPathField.stringValue = [basePath stringByAppendingString:@"_DM7.dm7f"];
        } else {
            self.detectedDirection = @"DM7_TO_M32";
            self.directionLabel.stringValue = @"Sens : Yamaha DM7 (.dm7f) -> Midas M32 (.scn complet)";
            self.directionLabel.textColor = [NSColor systemGreenColor];
            self.outputPathField.stringValue = [basePath stringByAppendingString:@"_M32.scn"];
        }
        self.outputPathField.enabled = YES;
    } else {
        self.detectedDirection = @"BATCH";
        self.inputPathField.stringValue = [NSString stringWithFormat:@"%lu fichiers selectionnes (Mode Lot / Batch)", (unsigned long)validFiles.count];
        self.directionLabel.stringValue = [NSString stringWithFormat:@"Mode Lot (Batch) : %lu fichiers prets a convertir", (unsigned long)validFiles.count];
        self.directionLabel.textColor = [NSColor systemPurpleColor];
        self.outputPathField.stringValue = @"(Enregistrement automatique dans le dossier d'origine)";
        self.outputPathField.enabled = NO;
    }
    self.convertButton.enabled = YES;
    self.statusLabel.stringValue = @"";
}

- (void)selectInputFile:(id)sender {
    NSOpenPanel *panel = [NSOpenPanel openPanel];
    panel.canChooseFiles = YES;
    panel.canChooseDirectories = YES;
    panel.allowsMultipleSelection = YES;
    if ([panel runModal] == NSModalResponseOK) [self handleDroppedURLs:panel.URLs];
}

- (void)selectTemplateFile:(id)sender {
    NSOpenPanel *panel = [NSOpenPanel openPanel];
    if ([panel runModal] == NSModalResponseOK) self.templatePathField.stringValue = panel.URL.path;
}

- (void)selectOutputFile:(id)sender {
    NSSavePanel *panel = [NSSavePanel savePanel];
    if (self.outputPathField.stringValue.length > 0 && self.batchURLs.count == 1) {
        NSURL *currentOut = [NSURL fileURLWithPath:self.outputPathField.stringValue];
        panel.directoryURL = [currentOut URLByDeletingLastPathComponent];
        panel.nameFieldStringValue = currentOut.lastPathComponent;
    }
    if ([panel runModal] == NSModalResponseOK) self.outputPathField.stringValue = panel.URL.path;
}

- (void)runConversion:(id)sender {
    std::string tplPath = [self.templatePathField.stringValue UTF8String];
    int okCount = 0;
    NSURL *lastOutURL = nil;

    for (NSURL *u in self.batchURLs) {
        std::string inPath = [u.path UTF8String];
        NSString *ext = u.pathExtension.lowercaseString;
        std::string outPath = (self.batchURLs.count == 1)
            ? [self.outputPathField.stringValue UTF8String]
            : [[[u.path stringByDeletingPathExtension] stringByAppendingString:([ext isEqualToString:@"scn"] ? @"_DM7.dm7f" : @"_M32.scn")] UTF8String];

        bool ok = false;
        if ([ext isEqualToString:@"scn"]) {
            if (tplPath.empty()) {
                self.statusLabel.stringValue = @"Veuillez selectionner un fichier modele base.dm7f.";
                self.statusLabel.textColor = [NSColor systemRedColor];
                return;
            }
            ok = convertM32ToDM7(inPath, outPath, tplPath);
        } else if ([ext isEqualToString:@"dm7f"]) {
            ok = convertDM7ToM32(inPath, outPath);
        }
        if (ok) {
            okCount++;
            lastOutURL = [NSURL fileURLWithPath:[NSString stringWithUTF8String:outPath.c_str()]];
        }
    }

    if (okCount > 0) {
        self.statusLabel.stringValue = [NSString stringWithFormat:@"%d/%lu conversion(s) reussie(s) + Rapport genere !", okCount, (unsigned long)self.batchURLs.count];
        self.statusLabel.textColor = [NSColor systemGreenColor];
        if (lastOutURL) {
            [[NSWorkspace sharedWorkspace] activateFileViewerSelectingURLs:@[lastOutURL]];
            NSString *repPath = [lastOutURL.path stringByAppendingString:@"_Rapport.txt"];
            if ([[NSFileManager defaultManager] fileExistsAtPath:repPath]) {
                [[NSWorkspace sharedWorkspace] openURL:[NSURL fileURLWithPath:repPath]];
            }
        }
    } else {
        self.statusLabel.stringValue = @"Erreur lors de la conversion.";
        self.statusLabel.textColor = [NSColor systemRedColor];
    }
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)sender { return YES; }

@end

int main(int argc, const char * argv[]) {
    @autoreleasepool {
        NSApplication *app = [NSApplication sharedApplication];
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];
        AppDelegate *delegate = [[AppDelegate alloc] init];
        [app setDelegate:delegate];
        [app run];
    }
    return 0;
}
