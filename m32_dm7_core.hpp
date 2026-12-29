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
#include <stdexcept>

namespace MBDFOffsets {
    constexpr size_t kCurrentBlockSize     = 402756;
    constexpr size_t kSceneBlockSize       = 401516;
    constexpr size_t kSceneBlockShift      = 23552;

    constexpr size_t kChannelStart         = 23070;
    constexpr size_t kChannelStride        = 1785;
    constexpr size_t kStereoTypeRelOffset  = 8;
    constexpr size_t kNameOffset           = 0;
    constexpr size_t kNameMaxLen           = 64;
    constexpr size_t kColorOffset          = 64;
    constexpr size_t kColorMaxLen          = 8;
    constexpr size_t kPatchPortOffset      = 84;
    constexpr size_t kPreampFlagsOffset    = 101;
    constexpr size_t kGainOffset           = 102;
    constexpr size_t kHpfOnOffset          = 124;
    constexpr size_t kHpfFreqOffset        = 125;
    constexpr size_t kChEqOnOffset         = 174;
    constexpr size_t kChEqBand1Offset      = 190;

    constexpr size_t kGateOnOffset         = 469;
    constexpr size_t kGateThreshOffset     = 487;
    constexpr size_t kGateRangeOffset      = 495;
    constexpr size_t kGateAttackOffset     = 499;
    constexpr size_t kGateReleaseOffset    = 503;

    constexpr size_t kCompOnOffset         = 891;
    constexpr size_t kCompThreshOffset     = 909;
    constexpr size_t kCompRatioOffset      = 913;
    constexpr size_t kCompReleaseOffset    = 917;
    constexpr size_t kCompAttackOffset     = 921;
    constexpr size_t kCompMakeupOffset     = 925;

    constexpr size_t kMixSend1Offset       = 1316;
    constexpr size_t kMixSendStride        = 7;
    constexpr size_t kPanOffset            = 1746;
    constexpr size_t kDcaMaskOffset        = 1752;
    constexpr size_t kMuteGrpMaskOffset    = 1755;
    constexpr size_t kChMuteOffset         = 1766;
    constexpr size_t kChFaderOffset        = 1768;

    constexpr size_t kBusStart             = 237271;
    constexpr size_t kBusStride            = 647;
    constexpr size_t kBusEqOnOffset        = 127;
    constexpr size_t kBusEqBand1Offset     = 143;
    constexpr size_t kBusMtxSend1Offset    = 506;
    constexpr size_t kBusMuteOffset        = 610;
    constexpr size_t kBusFaderOffset       = 611;

    constexpr size_t kMtxStart             = 268319;
    constexpr size_t kMtxStride            = 518;
    constexpr size_t kMainStart            = 274533;
    constexpr size_t kMainStride           = 743;
    constexpr size_t kMainMuteOffset       = 706;
    constexpr size_t kMainFaderOffset      = 707;

    constexpr size_t kDcaStart             = 277505;
    constexpr size_t kDcaStride            = 88;
    constexpr size_t kDcaMuteOffset        = 80;
    constexpr size_t kDcaFaderOffset       = 81;
}

struct EQBand { std::string type = "PEQ"; double freq = 1000.0; double gain = 0.0; double q = 2.0; };
struct GateData { bool on = false; double threshold = -60.0; double range = 60.0; double attack = 1.0; double release = 100.0; };
struct CompData { bool on = false; double threshold = 0.0; double ratio = 3.0; double makeup = 0.0; double attack = 10.0; double release = 100.0; };
struct SendData { bool on = false; double levelDb = -100.0; bool postFader = true; };
struct FXSlotData { int slot = 1; std::string type = "HALL"; double param1 = 1.8; double param2 = 20.0; };
struct GEQSlotData { int slot = 5; std::string type = ""; float bands[31] = {0}; bool active = false; };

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
    FXSlotData fx[8];
    GEQSlotData geq[4];
    int eqActive = 0;
    int dynActive = 0;
    int sendActive = 0;
    int linkCount = 0;
};

struct ConvertResult {
    bool success = false;
    std::string errorMessage = "";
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

// Décompression zlib dynamique par blocs de 64 Ko (sans plafond fixe de taille)
inline bool decompressZlibAt(const std::vector<uint8_t>& src, size_t offset, std::vector<uint8_t>& outDec, size_t& compressedBytesRead) {
    if (offset >= src.size()) return false;
    z_stream strm{};
    strm.next_in = const_cast<Bytef*>(src.data() + offset);
    strm.avail_in = static_cast<uInt>(src.size() - offset);
    if (inflateInit(&strm) != Z_OK) return false;

    outDec.clear();
    uint8_t chunk[65536];
    int ret = Z_OK;
    do {
        strm.next_out = chunk;
        strm.avail_out = sizeof(chunk);
        ret = inflate(&strm, Z_NO_FLUSH);
        if (ret != Z_OK && ret != Z_STREAM_END) {
            inflateEnd(&strm);
            return false;
        }
        size_t produced = sizeof(chunk) - strm.avail_out;
        outDec.insert(outDec.end(), chunk, chunk + produced);
    } while (ret != Z_STREAM_END);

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

inline void patchMBDFMemoryBlock(std::vector<uint8_t>& dec, std::map<std::string, StripData>& strips, size_t shift, bool forceDantePatch) {
    using namespace MBDFOffsets;
    for (int i = 1; i <= 32; ++i) {
        const auto& st = strips["CH_" + std::to_string(i)];
        size_t off = (kChannelStart + shift) + (i - 1) * kChannelStride;
        if (off >= kStereoTypeRelOffset && off + kChannelStride <= dec.size()) {
            writeFixedString(dec, off - kStereoTypeRelOffset, 8, st.stereoLinked ? "STEREO" : "MONO");
        }
        writeFixedString(dec, off + kNameOffset, kNameMaxLen, st.name);
        writeFixedString(dec, off + kColorOffset, kColorMaxLen, st.color);
        if (off + kChannelStride <= dec.size()) {
            if (forceDantePatch) {
                dec[off + kPatchPortOffset]     = 0x00;
                dec[off + kPatchPortOffset + 1] = static_cast<uint8_t>(i - 1);
                dec[off + kPatchPortOffset + 2] = 0xa0;
                dec[off + kPatchPortOffset + 3] = 0x01;
            }
            uint8_t flags = dec[off + kPreampFlagsOffset] & ~0x03;
            if (st.phaseInvert) flags |= 0x01;
            if (st.phantom48V)  flags |= 0x02;
            dec[off + kPreampFlagsOffset] = flags;
            writeI16LE(dec, off + kGainOffset, static_cast<int16_t>(std::round(std::clamp(st.gain, -6.0, 66.0) * 10.0)));
            dec[off + kHpfOnOffset] = st.hpfOn ? 0x01 : 0x00;
            writeU32LE(dec, off + kHpfFreqOffset, static_cast<uint32_t>(std::round(std::clamp(st.hpfFreq, 20.0, 600.0) * 10.0)));
            writeEQBands(dec, off, kChEqOnOffset, kChEqBand1Offset, 4, st);

            dec[off + kGateOnOffset] = st.gate.on ? 0x01 : 0x00;
            writeI32LE(dec, off + kGateThreshOffset, static_cast<int32_t>(std::round(std::clamp(st.gate.threshold, -80.0, 0.0) * 100.0)));
            writeI32LE(dec, off + kGateRangeOffset, static_cast<int32_t>(std::round(-std::clamp(st.gate.range, 0.0, 80.0) * 100.0)));
            writeU32LE(dec, off + kGateAttackOffset, static_cast<uint32_t>(std::round(std::clamp(st.gate.attack, 0.0, 120.0) * 100.0)));
            writeU32LE(dec, off + kGateReleaseOffset, static_cast<uint32_t>(std::round(std::clamp(st.gate.release, 5.0, 4000.0) * 100.0)));

            dec[off + kCompOnOffset] = st.comp.on ? 0x01 : 0x00;
            writeI32LE(dec, off + kCompThreshOffset, static_cast<int32_t>(std::round(std::clamp(st.comp.threshold, -60.0, 0.0) * 100.0)));
            uint32_t ratIdx = 13;
            if (st.comp.ratio <= 1.2) ratIdx = 1; else if (st.comp.ratio <= 1.5) ratIdx = 4;
            else if (st.comp.ratio <= 2.0) ratIdx = 7; else if (st.comp.ratio <= 3.0) ratIdx = 10;
            else if (st.comp.ratio <= 4.0) ratIdx = 12; else if (st.comp.ratio <= 6.0) ratIdx = 14;
            else if (st.comp.ratio <= 10.0) ratIdx = 16; else ratIdx = 18;
            writeU32LE(dec, off + kCompRatioOffset, ratIdx);
            writeU32LE(dec, off + kCompReleaseOffset, static_cast<uint32_t>(std::round(std::clamp(st.comp.release, 5.0, 4000.0) * 100.0)));
            writeU32LE(dec, off + kCompAttackOffset, static_cast<uint32_t>(std::round(std::clamp(st.comp.attack, 0.0, 120.0))));
            writeI32LE(dec, off + kCompMakeupOffset, static_cast<int32_t>(std::round(std::clamp(st.comp.makeup, 0.0, 24.0) * 10.0)));

            for (int s = 0; s < 16; ++s) {
                size_t sOff = off + kMixSend1Offset + s * kMixSendStride;
                dec[sOff] = st.sends[s].postFader ? 0x01 : 0x00;
                int16_t sLvl = (st.sends[s].levelDb <= -90.0) ? -32768 : static_cast<int16_t>(std::round(std::clamp(st.sends[s].levelDb, -138.0, 10.0) * 100.0));
                writeI16LE(dec, sOff + 3, sLvl);
                if (st.sends[s].on) dec[sOff + 6] |= 0x01; else dec[sOff + 6] &= ~0x01;
            }

            dec[off + kPanOffset] = static_cast<uint8_t>(static_cast<int8_t>(std::round(std::clamp(st.pan, -100.0, 100.0) * 0.63)));
            dec[off + kDcaMaskOffset] = static_cast<uint8_t>(st.dcaMask & 0xFF);
            dec[off + kMuteGrpMaskOffset] = static_cast<uint8_t>(st.muteGrpMask & 0x3F);
            if (st.mute) dec[off + kChMuteOffset] &= ~0x01; else dec[off + kChMuteOffset] |= 0x01;
            int16_t fdrVal = (st.faderDb <= -90.0) ? -32768 : static_cast<int16_t>(std::round(std::clamp(st.faderDb, -138.0, 10.0) * 100.0));
            writeI16LE(dec, off + kChFaderOffset, fdrVal);
        }
    }

    for (int i = 1; i <= 8; ++i) {
        const auto& st = strips["AUX_" + std::to_string(i)];
        size_t off = (kChannelStart + shift) + (32 + i - 1) * kChannelStride;
        writeFixedString(dec, off + kNameOffset, kNameMaxLen, st.name);
        writeFixedString(dec, off + kColorOffset, kColorMaxLen, st.color);
        if (off + kChannelStride <= dec.size()) {
            writeEQBands(dec, off, kChEqOnOffset, kChEqBand1Offset, 4, st);
            for (int s = 0; s < 16; ++s) {
                size_t sOff = off + kMixSend1Offset + s * kMixSendStride;
                dec[sOff] = st.sends[s].postFader ? 0x01 : 0x00;
                int16_t sLvl = (st.sends[s].levelDb <= -90.0) ? -32768 : static_cast<int16_t>(std::round(std::clamp(st.sends[s].levelDb, -138.0, 10.0) * 100.0));
                writeI16LE(dec, sOff + 3, sLvl);
                if (st.sends[s].on) dec[sOff + 6] |= 0x01; else dec[sOff + 6] &= ~0x01;
            }
            if (st.mute) dec[off + kChMuteOffset] &= ~0x01; else dec[off + kChMuteOffset] |= 0x01;
            int16_t fdrVal = (st.faderDb <= -90.0) ? -32768 : static_cast<int16_t>(std::round(std::clamp(st.faderDb, -138.0, 10.0) * 100.0));
            writeI16LE(dec, off + kChFaderOffset, fdrVal);
        }
    }

    for (int i = 1; i <= 16; ++i) {
        const auto& st = strips["BUS_" + std::to_string(i)];
        size_t off = (kBusStart + shift) + (i - 1) * kBusStride;
        writeFixedString(dec, off + kNameOffset, kNameMaxLen, st.name);
        writeFixedString(dec, off + kColorOffset, kColorMaxLen, st.color);
        writeEQBands(dec, off, kBusEqOnOffset, kBusEqBand1Offset, 4, st);
        if (off + kBusStride <= dec.size()) {
            for (int m = 0; m < 6; ++m) {
                size_t mOff = off + kBusMtxSend1Offset + m * kMixSendStride;
                dec[mOff] = st.sends[m].postFader ? 0x01 : 0x00;
                int16_t mLvl = (st.sends[m].levelDb <= -90.0) ? -32768 : static_cast<int16_t>(std::round(std::clamp(st.sends[m].levelDb, -138.0, 10.0) * 100.0));
                writeI16LE(dec, mOff + 3, mLvl);
                if (st.sends[m].on) dec[mOff + 6] |= 0x01; else dec[mOff + 6] &= ~0x01;
            }
            if (st.mute) dec[off + kBusMuteOffset] &= ~0x01; else dec[off + kBusMuteOffset] |= 0x01;
            int16_t fdrVal = (st.faderDb <= -90.0) ? -32768 : static_cast<int16_t>(std::round(std::clamp(st.faderDb, -138.0, 10.0) * 100.0));
            writeI16LE(dec, off + kBusFaderOffset, fdrVal);
        }
    }

    for (int i = 1; i <= 6; ++i) {
        const auto& st = strips["MTX_" + std::to_string(i)];
        size_t off = (kMtxStart + shift) + (i - 1) * kMtxStride;
        writeFixedString(dec, off + kNameOffset, kNameMaxLen, st.name);
        writeFixedString(dec, off + kColorOffset, kColorMaxLen, st.color);
        writeEQBands(dec, off, kBusEqOnOffset, kBusEqBand1Offset, 4, st);
    }

    auto writeMainBlock = [&](size_t mOff, const StripData& st) {
        writeFixedString(dec, mOff + kNameOffset, kNameMaxLen, st.name);
        writeFixedString(dec, mOff + kColorOffset, kColorMaxLen, st.color);
        writeEQBands(dec, mOff, kBusEqOnOffset, kBusEqBand1Offset, 6, st);
        if (mOff + kMainStride <= dec.size()) {
            if (st.mute) dec[mOff + kMainMuteOffset] &= ~0x01; else dec[mOff + kMainMuteOffset] |= 0x01;
            int16_t fVal = (st.faderDb <= -90.0) ? -32768 : static_cast<int16_t>(std::round(std::clamp(st.faderDb, -138.0, 10.0) * 100.0));
            writeI16LE(dec, mOff + kMainFaderOffset, fVal);
        }
    };
    writeMainBlock(kMainStart + shift, strips["MAIN_1"]);
    writeMainBlock(kMainStart + shift + kMainStride, strips["MAIN_1"]);
    writeMainBlock(kMainStart + shift + 2 * kMainStride, strips["MAIN_2"]);

    for (int i = 1; i <= 8; ++i) {
        const auto& st = strips["DCA_" + std::to_string(i)];
        size_t off = (kDcaStart + shift) + (i - 1) * kDcaStride;
        writeFixedString(dec, off + kNameOffset, kNameMaxLen, st.name);
        writeFixedString(dec, off + kColorOffset, kColorMaxLen, st.color);
        if (off + kDcaStride <= dec.size()) {
            if (st.mute) dec[off + kDcaMuteOffset] &= ~0x01; else dec[off + kDcaMuteOffset] |= 0x01;
            int16_t fVal = (st.faderDb <= -90.0) ? -32768 : static_cast<int16_t>(std::round(std::clamp(st.faderDb, -138.0, 10.0) * 100.0));
            writeI16LE(dec, off + kDcaFaderOffset, fVal);
        }
    }
}

inline ShowParseResult parseM32Stream(std::istream& inStream, const std::string& defaultSceneName = "Scene") {
    ShowParseResult res;
    res.sceneName = defaultSceneName;
    auto initStrip = [&](const std::string& type, int idx, const std::string& defName) {
        StripData st; st.type = type; st.index = idx; st.name = defName;
        res.strips[type + "_" + std::to_string(idx)] = st;
    };
    for (int i = 1; i <= 32; ++i) initStrip("CH", i, "CH " + std::to_string(i));
    for (int i = 1; i <= 8; ++i)  initStrip("AUX", i, "Aux " + std::to_string(i));
    for (int i = 1; i <= 16; ++i) initStrip("BUS", i, "Bus " + std::to_string(i));
    for (int i = 1; i <= 6; ++i)  initStrip("MTX", i, "Mtx " + std::to_string(i));
    for (int i = 1; i <= 8; ++i)  initStrip("DCA", i, "DCA " + std::to_string(i));
    initStrip("MAIN", 1, "Main LR");
    initStrip("MAIN", 2, "Mono/C");

    std::string line;
    while (std::getline(inStream, line)) {
        line = trim(line);
        if (line.empty()) continue;
        if (line[0] == '#') {
            std::string sn = extractM32Name(line);
            if (!sn.empty()) res.sceneName = sn;
            continue;
        }
        if (line[0] != '/') continue;

        if (line.rfind("/config/chlink ", 0) == 0) {
            auto tok = split(line, ' ');
            for (size_t k = 1; k < tok.size() && k <= 16; ++k) {
                if (tok[k] == "ON") {
                    int chA = static_cast<int>(k * 2 - 1);
                    res.strips["CH_" + std::to_string(chA)].stereoLinked = true;
                    res.strips["CH_" + std::to_string(chA + 1)].stereoLinked = true;
                    res.linkCount++;
                }
            }
            continue;
        }
        if (line.rfind("/config/buslink ", 0) == 0) {
            auto tok = split(line, ' ');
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
            if (fxIdx >= 1 && fxIdx <= 8) {
                res.fx[fxIdx - 1].slot = fxIdx;
                if (line.find("/type ") != std::string::npos) {
                    auto tok = split(line, ' ');
                    if (tok.size() >= 2) {
                        res.fx[fxIdx - 1].type = tok[1];
                        if (fxIdx >= 5 && (tok[1].find("GEQ") != std::string::npos || tok[1].find("TEQ") != std::string::npos)) {
                            res.geq[fxIdx - 5].slot = fxIdx;
                            res.geq[fxIdx - 5].type = tok[1];
                            res.geq[fxIdx - 5].active = true;
                        }
                    }
                } else if (line.find("/par ") != std::string::npos) {
                    auto tok = split(line, ' ');
                    if (tok.size() >= 3) {
                        try { res.fx[fxIdx - 1].param1 = std::stod(tok[1]); } catch (...) {}
                        try { res.fx[fxIdx - 1].param2 = std::stod(tok[2]); } catch (...) {}
                    }
                    if (fxIdx >= 5) {
                        for (size_t b = 1; b < tok.size() && b <= 31; ++b) {
                            try { res.geq[fxIdx - 5].bands[b - 1] = std::stof(tok[b]); } catch (...) {}
                        }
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


inline ShowParseResult parseM32SceneFile(const std::string& inputPath) {
    std::ifstream inFile(inputPath);
    if (!inFile.is_open()) throw std::runtime_error("Impossible d'ouvrir le fichier source M32 (.scn).");
    return parseM32Stream(inFile, "Scene");
}

inline std::vector<ShowParseResult> parseM32ShowFile(const std::string& shwPath) {
    std::ifstream inFile(shwPath);
    if (!inFile.is_open()) throw std::runtime_error("Impossible d'ouvrir le fichier Show M32 (.shw).");
    std::vector<ShowParseResult> scenes;
    std::stringstream currentSceneBuf;
    std::string currentName = "Scene 1";
    bool inScene = false;
    std::string line;
    while (std::getline(inFile, line)) {
        std::string tr = trim(line);
        if (tr.rfind("scene ", 0) == 0 || (tr.size() > 5 && tr[0] == '#' && tr.find("scene") != std::string::npos)) {
            if (inScene) {
                currentSceneBuf.seekg(0);
                scenes.push_back(parseM32Stream(currentSceneBuf, currentName));
                currentSceneBuf.str("");
                currentSceneBuf.clear();
            }
            inScene = true;
            std::string extracted = extractM32Name(tr);
            currentName = extracted.empty() ? ("Scene " + std::to_string(scenes.size() + 1)) : extracted;
        } else if (inScene && !tr.empty() && tr[0] == '/') {
            currentSceneBuf << tr << "\n";
        }
    }
    if (inScene) {
        currentSceneBuf.seekg(0);
        scenes.push_back(parseM32Stream(currentSceneBuf, currentName));
    }
    if (scenes.empty()) {
        inFile.clear();
        inFile.seekg(0);
        scenes.push_back(parseM32Stream(inFile, "Show Main"));
    }
    return scenes;
}

inline ConvertResult writeDM7FromScenesEx(const std::vector<ShowParseResult>& scenes, const std::string& outputPath, const std::string& templateDm7Path, bool forceDantePatch) {
    using namespace MBDFOffsets;
    try {
        if (scenes.empty()) return {false, "Aucune scène M32 valide à convertir."};
        std::ifstream tplFile(templateDm7Path, std::ios::binary);
        if (!tplFile.is_open()) return {false, "Fichier modèle Yamaha DM7 (base.dm7f) introuvable."};
        std::vector<uint8_t> fileData((std::istreambuf_iterator<char>(tplFile)), std::istreambuf_iterator<char>());
        tplFile.close();

        const std::string magic = "#YAMAHA MBDFProjectFile";
        if (fileData.size() < 1024 || std::memcmp(fileData.data(), magic.data(), magic.size()) != 0) {
            return {false, "Le fichier modèle n'est pas un projet Yamaha DM7 valide (#YAMAHA MBDFProjectFile)."};
        }

        struct ZlibChunk { size_t offset; size_t origCompSize; std::vector<uint8_t> newCompData; };
        std::vector<ZlibChunk> chunks;
        int sceneSlotIdx = 0;
        size_t detectedCurrentSize = 0;

        for (size_t pos = 0; pos + 2 < fileData.size(); ++pos) {
            if (fileData[pos] == 0x78 && (fileData[pos+1] == 0x9c || fileData[pos+1] == 0xda || fileData[pos+1] == 0x01)) {
                std::vector<uint8_t> dec;
                size_t compRead = 0;
                if (decompressZlibAt(fileData, pos, dec, compRead)) {
                    bool isMemoryBlock = (dec.size() == kCurrentBlockSize || dec.size() == kSceneBlockSize || dec.size() > 280000);
                    if (isMemoryBlock) {
                        if (detectedCurrentSize == 0) detectedCurrentSize = dec.size();
                        bool isSceneSlot = (dec.size() != detectedCurrentSize) || (chunks.size() >= 2);
                        size_t shift = (dec.size() == kSceneBlockSize) ? kSceneBlockShift : 0;
                        ShowParseResult targetScene = scenes[0];
                        if (isSceneSlot && scenes.size() > 1) {
                            targetScene = scenes[std::min(static_cast<size_t>(sceneSlotIdx), scenes.size() - 1)];
                            sceneSlotIdx++;
                        }
                        patchMBDFMemoryBlock(dec, targetScene.strips, shift, forceDantePatch);
                        std::vector<uint8_t> reComp;
                        if (compressZlib(dec, reComp)) chunks.push_back({pos, compRead, reComp});
                    }
                    pos += compRead - 1;
                }
            }
        }
        if (chunks.empty()) return {false, "Aucun bloc mémoire DM7 compatible trouvé dans le fichier modèle."};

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

        if (std::ifstream(outputPath).good()) std::rename(outputPath.c_str(), (outputPath + ".bak").c_str());
        std::ofstream outFile(outputPath, std::ios::binary);
        if (!outFile.is_open()) return {false, "Permission d'écriture refusée sur le fichier de destination."};
        outFile.write(reinterpret_cast<const char*>(outBuf.data()), outBuf.size());
        outFile.close();

        std::ofstream logFile(outputPath + "_Rapport.txt");
        if (logFile.is_open()) {
            const auto& s0 = scenes[0];
            logFile << "=== RAPPORT DE CONVERSION MIDAS M32 -> YAMAHA DM7 (v12.0.0 Stage Edition) ===\n";
            logFile << "Destination : " << outputPath << " | Scenes assemblees : " << scenes.size() << "\n";
            logFile << "Patch I/O : " << (forceDantePatch ? "Remappe Dante 1..32" : "Conserve depuis modele DM7") << "\n";
            logFile << "Paires Stereo Link : " << s0.linkCount << " | EQ actives : " << s0.eqActive << " | Comp actifs : " << s0.dynActive << " | Sends actifs : " << s0.sendActive << "\n\n";
            logFile << "--- RACKS D'EFFETS DETECTES (M32 FX 1..4) ---\n";
            for (int f = 0; f < 4; ++f) {
                logFile << "FX " << (f+1) << " : " << s0.fx[f].type << " (Par1: " << s0.fx[f].param1 << ", Par2: " << s0.fx[f].param2 << ")\n";
            }
                    logFile << "\n--- EGALISEURS GRAPHIQUES GEQ 31 BANDES (M32 FX 5..8) ---\n";
        bool hasGeq = false;
        for (int g = 0; g < 4; ++g) {
            if (s0.geq[g].active) {
                hasGeq = true;
                logFile << "FX " << s0.geq[g].slot << " (" << s0.geq[g].type << ") : ";
                for (int b = 0; b < 31; ++b) {
                    if (std::abs(s0.geq[g].bands[b]) > 0.1f) logFile << "B" << (b+1) << ":" << std::showpos << s0.geq[g].bands[b] << std::noshowpos << "dB ";
                }
                logFile << "\n";
            }
        }
        if (!hasGeq) logFile << "Aucun rack GEQ actif detecte.\n";

        logFile << "\n--- DETAIL DES 32 TRANCHES (SCENE 1) ---\n";
            for (int i = 1; i <= 32; ++i) {
                const auto& st = s0.strips.at("CH_" + std::to_string(i));
                logFile << "CH " << std::setw(2) << i << " : \"" << st.name << "\" (" << st.color << (st.stereoLinked ? ", STEREO" : "")
                        << ") | Gain: " << st.gain << " dB | 48V: " << (st.phantom48V?"ON":"OFF")
                        << " | HPF: " << (st.hpfOn?"ON":"OFF") << " (" << st.hpfFreq << "Hz) | EQ: " << (st.eqOn?"ON":"OFF")
                        << " | Comp: " << (st.comp.on?"ON":"OFF") << " | Fader: " << st.faderDb << " dB\n";
            }
            logFile.close();
        }

        const auto& s0 = scenes[0];
        // Generation de la Fiche de Patch Stage imprimable (_PatchList.html) et tableur (_PatchList.csv)
        auto colorToCssHex = [](const std::string& c) -> std::string {
            if (c == "Red")    return "#e74c3c";
            if (c == "Green")  return "#2ecc71";
            if (c == "Yellow") return "#f1c40f";
            if (c == "Blue")   return "#3498db";
            if (c == "Purple") return "#9b59b6";
            if (c == "Cyan")   return "#1abc9c";
            if (c == "White")  return "#ecf0f1";
            return "#3498db";
        };

        std::ofstream csvFile(outputPath + "_PatchList.csv");
        if (csvFile.is_open()) {
            csvFile << "\xEF\xBB\xBF"; // BOM UTF-8 pour Excel / Numbers
            csvFile << "Voie;Nom Instrument;Couleur;Couplage;+48V;Phase;Gain (dB);HPF;Port Entree DM7\n";
            for (int i = 1; i <= 32; ++i) {
                const auto& st = s0.strips.at("CH_" + std::to_string(i));
                std::string portStr = forceDantePatch ? ("Dante In " + std::to_string(i)) : ("Template In " + std::to_string(i));
                csvFile << "CH " << i << ";" << st.name << ";" << st.color << ";"
                        << (st.stereoLinked ? "STEREO" : "MONO") << ";"
                        << (st.phantom48V ? "OUI" : "NON") << ";"
                        << (st.phaseInvert ? "INV" : "NORM") << ";"
                        << st.gain << ";"
                        << (st.hpfOn ? (std::to_string((int)st.hpfFreq) + " Hz") : "OFF") << ";"
                        << portStr << "\n";
            }
            csvFile << "\nMix Bus;Nom Retour / Bus;Couleur;Couplage;Fader (dB)\n";
            for (int b = 1; b <= 16; ++b) {
                const auto& bus = s0.strips.at("BUS_" + std::to_string(b));
                csvFile << "MIX " << b << ";" << bus.name << ";" << bus.color << ";"
                        << (bus.stereoLinked ? "STEREO" : "MONO") << ";" << bus.faderDb << "\n";
            }
            csvFile.close();
        }

        std::ofstream htmlFile(outputPath + "_PatchList.html");
        if (htmlFile.is_open()) {
            htmlFile << "<!DOCTYPE html><html lang=\"fr\"><head><meta charset=\"UTF-8\">"
                     << "<title>Fiche de Patch Stage — " << s0.sceneName << "</title>"
                     << "<style>"
                     << "body{font-family:-apple-system,BlinkMacSystemFont,'Segoe UI',Roboto,sans-serif;margin:24px;color:#1e293b;background:#fff;}"
                     << "h1{font-size:20px;margin-bottom:4px;} .sub{color:#64748b;font-size:13px;margin-bottom:18px;}"
                     << "h2{font-size:15px;margin-top:24px;border-bottom:2px solid #cbd5e1;padding-bottom:4px;}"
                     << "table{width:100%;border-collapse:collapse;font-size:12px;margin-top:8px;}"
                     << "th{background:#0f172a;color:#fff;text-align:left;padding:7px 8px;}"
                     << "td{border-bottom:1px solid #e2e8f0;padding:6px 8px;}"
                     << "tr:nth-child(even){background:#f8fafc;}"
                     << ".badge{display:inline-block;padding:2px 8px;border-radius:4px;font-weight:600;font-size:11px;border:1px solid rgba(0,0,0,0.15);}"
                     << ".p48{background:#fee2e2;color:#b91c1c;font-weight:bold;padding:2px 6px;border-radius:3px;}"
                     << ".st{background:#e0e7ff;color:#3730a3;font-weight:bold;padding:2px 6px;border-radius:3px;}"
                     << "@media print{body{margin:10px;} .no-print{display:none;}}"
                     << "</style></head><body>"
                     << "<div class=\"no-print\" style=\"float:right;\"><button onclick=\"window.print()\" style=\"padding:8px 14px;cursor:pointer;font-weight:bold;\">🖨️ Imprimer / Export PDF</button></div>"
                     << "<h1>🎛️ Fiche de Patch Scène & Régie — " << s0.sceneName << "</h1>"
                     << "<div class=\"sub\">Généré par <b>M32 DM7 Converter v12.0.0</b> (LGProd-Audio) | Scènes : " << scenes.size()
                     << " | Routage : <b>" << (forceDantePatch ? "Dante 1..32" : "Patch Modèle DM7") << "</b></div>"
                     << "<h2>1. Patch Entrées (Channels 1 – 32)</h2>"
                     << "<table><thead><tr><th>Voie</th><th>Instrument / Source</th><th>Couleur</th><th>Lien</th><th>+48V</th><th>Gain</th><th>HPF</th><th>Port DM7</th></tr></thead><tbody>";

            for (int i = 1; i <= 32; ++i) {
                const auto& st = s0.strips.at("CH_" + std::to_string(i));
                std::string hex = colorToCssHex(st.color);
                std::string txtCol = (st.color == "Yellow" || st.color == "White" || st.color == "Cyan" || st.color == "Green") ? "#0f172a" : "#ffffff";
                htmlFile << "<tr><td><b>CH " << std::setw(2) << std::setfill('0') << i << "</b></td>"
                         << "<td><b>" << st.name << "</b></td>"
                         << "<td><span class=\"badge\" style=\"background:" << hex << ";color:" << txtCol << ";\">" << st.color << "</span></td>"
                         << "<td>" << (st.stereoLinked ? "<span class=\"st\">STEREO</span>" : "Mono") << "</td>"
                         << "<td>" << (st.phantom48V ? "<span class=\"p48\">+48V</span>" : "—") << "</td>"
                         << "<td>" << (st.gain >= 0 ? "+" : "") << std::fixed << std::setprecision(1) << st.gain << " dB</td>"
                         << "<td>" << (st.hpfOn ? (std::to_string((int)st.hpfFreq) + " Hz") : "OFF") << "</td>"
                         << "<td>" << (forceDantePatch ? ("Dante " + std::to_string(i)) : ("Modèle " + std::to_string(i))) << "</td></tr>";
            }

            htmlFile << "</tbody></table><h2>2. Mix Bus & Retours Scène (Mix 1 – 16)</h2>"
                     << "<table><thead><tr><th>Bus</th><th>Affectation / Retour</th><th>Couleur</th><th>Mode</th><th>Fader</th></tr></thead><tbody>";

            for (int b = 1; b <= 16; ++b) {
                const auto& bus = s0.strips.at("BUS_" + std::to_string(b));
                std::string hex = colorToCssHex(bus.color);
                std::string txtCol = (bus.color == "Yellow" || bus.color == "White" || bus.color == "Cyan" || bus.color == "Green") ? "#0f172a" : "#ffffff";
                htmlFile << "<tr><td><b>MIX " << std::setw(2) << std::setfill('0') << b << "</b></td>"
                         << "<td><b>" << bus.name << "</b></td>"
                         << "<td><span class=\"badge\" style=\"background:" << hex << ";color:" << txtCol << ";\">" << bus.color << "</span></td>"
                         << "<td>" << (bus.stereoLinked ? "<span class=\"st\">STEREO</span>" : "Mono") << "</td>"
                         << "<td>" << std::fixed << std::setprecision(1) << bus.faderDb << " dB</td></tr>";
            }
            htmlFile << "</tbody></table></body></html>";
            htmlFile.close();
        }

        return {true, ""};
    } catch (const std::exception& e) {
        return {false, e.what()};
    }
}

inline bool writeDM7FromScenes(const std::vector<ShowParseResult>& scenes, const std::string& outputPath, const std::string& templateDm7Path, bool forceDantePatch) {
    return writeDM7FromScenesEx(scenes, outputPath, templateDm7Path, forceDantePatch).success;
}

inline bool convertM32ToDM7(const std::string& inputPath, const std::string& outputPath, const std::string& templateDm7Path, bool forceDantePatch = false) {
    try { return writeDM7FromScenesEx({ parseM32SceneFile(inputPath) }, outputPath, templateDm7Path, forceDantePatch).success; }
    catch (...) { return false; }
}

inline ConvertResult convertDM7ToM32Ex(const std::string& inputPath, const std::string& outputPath) {
    using namespace MBDFOffsets;
    try {
        std::ifstream inFile(inputPath, std::ios::binary);
        if (!inFile.is_open()) return {false, "Impossible d'ouvrir le fichier Yamaha DM7 (.dm7f)."};
        std::vector<uint8_t> fileData((std::istreambuf_iterator<char>(inFile)), std::istreambuf_iterator<char>());
        inFile.close();

        const std::string magic = "#YAMAHA MBDFProjectFile";
        if (fileData.size() < 1024 || std::memcmp(fileData.data(), magic.data(), magic.size()) != 0) {
            return {false, "En-tête #YAMAHA MBDFProjectFile invalide."};
        }

        std::vector<uint8_t> dec;
        bool foundCurrent = false;
        for (size_t pos = 0; pos + 2 < fileData.size(); ++pos) {
            if (fileData[pos] == 0x78 && (fileData[pos+1] == 0x9c || fileData[pos+1] == 0xda || fileData[pos+1] == 0x01)) {
                size_t compRead = 0;
                if (decompressZlibAt(fileData, pos, dec, compRead) && (dec.size() == kCurrentBlockSize || dec.size() > 280000)) { foundCurrent = true; break; }
            }
        }
        if (!foundCurrent) return {false, "Bloc mémoire actif Current introuvable dans le projet DM7."};

        std::ofstream outFile(outputPath);
        if (!outFile.is_open()) return {false, "Permission d'écriture refusée sur le fichier .scn de sortie."};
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
            size_t off = kChannelStart + (i - 1) * kChannelStride;
            std::ostringstream s; s << std::setw(2) << std::setfill('0') << i;
            std::string base = "/ch/" + s.str();
            outFile << base << "/config \"" << readFixedString(dec, off + kNameOffset, kNameMaxLen).substr(0, 12) << "\" 1 " << mapYamahaColorToM32(readFixedString(dec, off + kColorOffset, kColorMaxLen)) << " 1\n";
            double gain = std::clamp(readI16LE(dec, off + kGainOffset) / 10.0, -12.0, 60.0);
            outFile << base << "/preamp " << (gain >= 0 ? "+" : "") << std::fixed << std::setprecision(1) << gain << " "
                    << ((dec[off + kPreampFlagsOffset] & 0x02) ? "ON" : "OFF") << " " << ((dec[off + kPreampFlagsOffset] & 0x01) ? "ON" : "OFF") << "\n";
            double hpfFreq = std::clamp(readU32LE(dec, off + kHpfFreqOffset) / 10.0, 20.0, 400.0);
            outFile << base << "/preamp/hpf " << (dec[off + kHpfOnOffset] ? "ON" : "OFF") << " " << std::fixed << std::setprecision(1) << hpfFreq << "\n";
            exportEQ(base, off, kChEqOnOffset, kChEqBand1Offset, 4);

            double gThr = std::clamp(readI32LE(dec, off + kGateThreshOffset) / 100.0, -80.0, 0.0);
            double gRng = std::clamp(-readI32LE(dec, off + kGateRangeOffset) / 100.0, 3.0, 60.0);
            outFile << base << "/gate " << (dec[off + kGateOnOffset] ? "ON" : "OFF") << " GATE " << gThr << " " << gRng << " 1.0 10.0 100.0 0\n";

            double cThr = std::clamp(readI32LE(dec, off + kCompThreshOffset) / 100.0, -60.0, 0.0);
            double cMg  = std::clamp(readI32LE(dec, off + kCompMakeupOffset) / 10.0, 0.0, 24.0);
            outFile << base << "/dyn " << (dec[off + kCompOnOffset] ? "ON" : "OFF") << " COMP PEAK LOG " << cThr << " 3.0 1 " << cMg << " 10.0 10.0 100.0 POST 0 100 OFF\n";

            for (int m = 0; m < 16; ++m) {
                size_t sOff = off + kMixSend1Offset + m * kMixSendStride;
                int16_t rawS = readI16LE(dec, sOff + 3);
                double sDb = (rawS <= -30000) ? -100.0 : (rawS / 100.0);
                std::ostringstream ms; ms << std::setw(2) << std::setfill('0') << (m + 1);
                outFile << base << "/mix/" << ms.str() << " " << ((dec[sOff + 6] & 0x01) ? "ON" : "OFF") << " "
                        << std::fixed << std::setprecision(4) << dbToM32Float(sDb) << " +0.0 " << (dec[sOff] ? "POST" : "PRE") << " 0\n";
            }

            int16_t rawF = readI16LE(dec, off + kChFaderOffset);
            double fDb = (rawF <= -30000) ? -100.0 : (rawF / 100.0);
            double pan = std::clamp(static_cast<int8_t>(dec[off + kPanOffset]) / 0.63, -100.0, 100.0);
            outFile << base << "/mix " << ((dec[off + kChMuteOffset] & 0x01) ? "ON" : "OFF") << " "
                    << std::fixed << std::setprecision(4) << dbToM32Float(fDb) << " ON " << (pan >= 0 ? "+" : "") << std::fixed << std::setprecision(1) << pan << " OFF 0.0000\n";
            outFile << base << "/grp " << static_cast<int>(dec[off + kDcaMaskOffset]) << " " << static_cast<int>(dec[off + kMuteGrpMaskOffset] & 0x3F) << "\n";
        }

        for (int i = 1; i <= 8; ++i) {
            size_t off = kChannelStart + (32 + i - 1) * kChannelStride;
            std::ostringstream s; s << std::setw(2) << std::setfill('0') << i;
            outFile << "/auxin/" << s.str() << "/config \"" << readFixedString(dec, off + kNameOffset, kNameMaxLen).substr(0, 12) << "\" 1 " << mapYamahaColorToM32(readFixedString(dec, off + kColorOffset, kColorMaxLen)) << " 1\n";
        }
        for (int i = 1; i <= 16; ++i) {
            size_t off = kBusStart + (i - 1) * kBusStride;
            std::ostringstream s; s << std::setw(2) << std::setfill('0') << i;
            std::string base = "/bus/" + s.str();
            outFile << base << "/config \"" << readFixedString(dec, off + kNameOffset, kNameMaxLen).substr(0, 12) << "\" 1 " << mapYamahaColorToM32(readFixedString(dec, off + kColorOffset, kColorMaxLen)) << " 1\n";
            exportEQ(base, off, kBusEqOnOffset, kBusEqBand1Offset, 4);
            int16_t rawF = readI16LE(dec, off + kBusFaderOffset);
            double fDb = (rawF <= -30000) ? -100.0 : (rawF / 100.0);
            outFile << base << "/mix " << ((dec[off + kBusMuteOffset] & 0x01) ? "ON" : "OFF") << " " << std::fixed << std::setprecision(4) << dbToM32Float(fDb) << " ON +0.0 OFF 0.0000\n";
        }
        for (int i = 1; i <= 6; ++i) {
            size_t off = kMtxStart + (i - 1) * kMtxStride;
            std::ostringstream s; s << std::setw(2) << std::setfill('0') << i;
            std::string base = "/mtx/" + s.str();
            outFile << base << "/config \"" << readFixedString(dec, off + kNameOffset, kNameMaxLen).substr(0, 12) << "\" 1 " << mapYamahaColorToM32(readFixedString(dec, off + kColorOffset, kColorMaxLen)) << " 1\n";
            exportEQ(base, off, kBusEqOnOffset, kBusEqBand1Offset, 4);
        }
        for (int i = 1; i <= 8; ++i) {
            size_t off = kDcaStart + (i - 1) * kDcaStride;
            outFile << "/dca/" << i << "/config \"" << readFixedString(dec, off + kNameOffset, kNameMaxLen).substr(0, 12) << "\" 1 " << mapYamahaColorToM32(readFixedString(dec, off + kColorOffset, kColorMaxLen)) << " 1\n";
        }
        outFile << "/main/st/config \"" << readFixedString(dec, kMainStart + kNameOffset, kNameMaxLen).substr(0, 12) << "\" 1 " << mapYamahaColorToM32(readFixedString(dec, kMainStart + kColorOffset, kColorMaxLen)) << " 1\n";
        exportEQ("/main/st", kMainStart, kBusEqOnOffset, kBusEqBand1Offset, 6);
        outFile << "/main/m/config \"" << readFixedString(dec, kMainStart + 2 * kMainStride + kNameOffset, kNameMaxLen).substr(0, 12) << "\" 1 " << mapYamahaColorToM32(readFixedString(dec, kMainStart + 2 * kMainStride + kColorOffset, kColorMaxLen)) << " 1\n";

        outFile.close();
        return {true, ""};
    } catch (const std::exception& e) {
        return {false, e.what()};
    }
}

inline bool convertDM7ToM32(const std::string& inputPath, const std::string& outputPath) {
    return convertDM7ToM32Ex(inputPath, outputPath).success;
}

inline int runCliMode(const std::vector<std::string>& args, const std::string& defaultTplPath) {
    std::string inPath, outPath, tplPath = defaultTplPath;
    bool dante = false;
    for (size_t i = 1; i < args.size(); ++i) {
        if ((args[i] == "--in" || args[i] == "-i") && i + 1 < args.size()) inPath = args[++i];
        else if ((args[i] == "--out" || args[i] == "-o") && i + 1 < args.size()) outPath = args[++i];
        else if ((args[i] == "--tpl" || args[i] == "-t") && i + 1 < args.size()) tplPath = args[++i];
        else if (args[i] == "--dante") dante = true;
        else if (args[i] == "--help" || args[i] == "-h") {
            std::cout << "M32 DM7 Converter v11.0.0 CLI (LGProd-Audio)\n"
                      << "Usage: M32DM7Converter --in <file.scn|.shw|.dm7f> [--out <output>] [--tpl <base.dm7f>] [--dante]\n";
            return 0;
        }
    }
    if (inPath.empty()) return -1;
    std::string ext = inPath.substr(inPath.find_last_of('.'));
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    if (outPath.empty()) {
        std::string base = inPath.substr(0, inPath.find_last_of('.'));
        outPath = (ext == ".dm7f") ? (base + "_M32.scn") : (base + "_DM7.dm7f");
    }
    ConvertResult res;
    if (ext == ".shw") res = writeDM7FromScenesEx(parseM32ShowFile(inPath), outPath, tplPath, dante);
    else if (ext == ".scn") res = writeDM7FromScenesEx({ parseM32SceneFile(inPath) }, outPath, tplPath, dante);
    else if (ext == ".dm7f") res = convertDM7ToM32Ex(inPath, outPath);
    else { std::cerr << "Extension non supportee: " << ext << "\n"; return 1; }

    if (res.success) { std::cout << "[OK] Converti avec succes -> " << outPath << "\n"; return 0; }
    std::cerr << "[ERREUR] " << res.errorMessage << "\n";
    return 1;
}
