// =============================================================================
//  Memory.h  -  インプロセス用メモリヘルパー + AOB シグネチャスキャナ
// -----------------------------------------------------------------------------
//  注入した DLL の中から、ゲーム本体のメモリを直接 読み書きするための土台。
//  Cheat Engine でやっていることを、コード側で再現するためのユーティリティ。
// =============================================================================
#pragma once
#include <Windows.h>
#include <Psapi.h>
#include <vector>
#include <string>
#include <sstream>
#include <cstdint>

namespace mem {

// --- 自プロセス（= 注入先ゲーム）のメインモジュール範囲を取得 ----------------
inline bool GetMainModuleRange(uintptr_t& start, size_t& size) {
    HMODULE hMod = GetModuleHandleA(nullptr); // EXE 本体
    MODULEINFO mi{};
    if (!GetModuleInformation(GetCurrentProcess(), hMod, &mi, sizeof(mi)))
        return false;
    start = reinterpret_cast<uintptr_t>(mi.lpBaseOfDll);
    size  = mi.SizeOfImage;
    return true;
}

// --- "48 8B 05 ?? ?? ?? ??" 形式のシグネチャ文字列をパース -------------------
//  ?? = ワイルドカード（任意のバイト）
struct Pattern {
    std::vector<uint8_t> bytes;
    std::vector<bool>    mask; // true = この位置は照合する
};

inline Pattern ParseSignature(const std::string& sig) {
    Pattern p;
    std::istringstream iss(sig);
    std::string tok;
    while (iss >> tok) {
        if (tok == "??" || tok == "?") {
            p.bytes.push_back(0);
            p.mask.push_back(false);
        } else {
            p.bytes.push_back(static_cast<uint8_t>(std::stoul(tok, nullptr, 16)));
            p.mask.push_back(true);
        }
    }
    return p;
}

// --- AOB スキャン：メインモジュールからシグネチャに一致する先頭アドレスを探す -
inline uintptr_t PatternScan(const std::string& signature) {
    uintptr_t base = 0; size_t size = 0;
    if (!GetMainModuleRange(base, size)) return 0;

    Pattern pat = ParseSignature(signature);
    const auto* data = reinterpret_cast<const uint8_t*>(base);
    const size_t patLen = pat.bytes.size();
    if (patLen == 0 || patLen > size) return 0;

    for (size_t i = 0; i <= size - patLen; ++i) {
        bool hit = true;
        for (size_t j = 0; j < patLen; ++j) {
            if (pat.mask[j] && data[i + j] != pat.bytes[j]) { hit = false; break; }
        }
        if (hit) return base + i;
    }
    return 0;
}

// --- 相対参照（RIP相対）を解決：mov rax,[rip+disp32] 等の参照先を得る -------
//  addr      : 命令の中の disp32(4byte) が始まるアドレス
//  instrLen  : disp32 の直後から次命令先頭までのバイト数（多くは 4）
inline uintptr_t ResolveRelative(uintptr_t addr, int dispOffset = 0, int instrLen = 4) {
    if (!addr) return 0;
    int32_t disp = *reinterpret_cast<int32_t*>(addr + dispOffset);
    return addr + dispOffset + instrLen + disp;
}

// --- 多段ポインタ解決：base から offsets を順にたどる ------------------------
inline uintptr_t ResolveChain(uintptr_t base, const std::vector<uintptr_t>& offsets) {
    uintptr_t cur = base;
    for (size_t i = 0; i < offsets.size(); ++i) {
        if (!cur) return 0;
        if (i + 1 < offsets.size())
            cur = *reinterpret_cast<uintptr_t*>(cur + offsets[i]); // 途中はデリファレンス
        else
            cur = cur + offsets[i];                                // 最後は加算のみ
    }
    return cur;
}

// --- 保護属性を一時解除して安全に書き込む -----------------------------------
template <typename T>
inline bool Write(uintptr_t address, const T& value) {
    if (!address) return false;
    DWORD oldProtect;
    if (!VirtualProtect((LPVOID)address, sizeof(T), PAGE_EXECUTE_READWRITE, &oldProtect))
        return false;
    *reinterpret_cast<T*>(address) = value;
    VirtualProtect((LPVOID)address, sizeof(T), oldProtect, &oldProtect);
    return true;
}

template <typename T>
inline T Read(uintptr_t address, const T& fallback = T{}) {
    if (!address) return fallback;
    return *reinterpret_cast<T*>(address);
}

// バイト列の書き込み（NOP 化やパッチ用）
inline bool Patch(uintptr_t address, const std::vector<uint8_t>& bytes) {
    if (!address) return false;
    DWORD oldProtect;
    if (!VirtualProtect((LPVOID)address, bytes.size(), PAGE_EXECUTE_READWRITE, &oldProtect))
        return false;
    memcpy((void*)address, bytes.data(), bytes.size());
    VirtualProtect((LPVOID)address, bytes.size(), oldProtect, &oldProtect);
    return true;
}

} // namespace mem
