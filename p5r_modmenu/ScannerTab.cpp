// ScannerTab.cpp - memory scanner UI + "Find what accesses" (AOB groundwork).
#include "Scanner.h"
#include "AccessWatch.h"
#include "imgui.h"
#include <cstdio>
#include <cstring>

void RenderScannerTab() {
    Scanner_Init();

    static int  searchValue = 0;
    static char status[128]  = "Ready";

    ImGui::TextUnformatted("Memory Scanner (4-byte int)");
    ImGui::Separator();

    ImGui::InputInt("Value", &searchValue);

    bool scanning = Scanner_IsScanning();
    ImGui::BeginDisabled(scanning);
    if (ImGui::Button("First Scan")) { Scanner_RequestFirstScan(searchValue); sprintf_s(status, "Scanning..."); }
    ImGui::SameLine();
    ImGui::BeginDisabled(!Scanner_FirstScanDone());
    if (ImGui::Button("Next Scan"))  { Scanner_RequestNextScan(searchValue);  sprintf_s(status, "Scanning..."); }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Reset")) { Scanner_Reset(); sprintf_s(status, "Reset"); }
    ImGui::EndDisabled();

    size_t count = Scanner_ResultCount();
    if (scanning)                     sprintf_s(status, "Scanning...");
    else if (Scanner_FirstScanDone()) sprintf_s(status, "Found: %zu", count);
    ImGui::Text("Status: %s", status);

    if (count > 100)
        ImGui::Text("Change the value in-game, then Next Scan to narrow.");

    ImGui::Separator();

    const size_t MAXSHOW = 200;
    static ScanResult buf[MAXSHOW];
    static int        editVal[MAXSHOW] = {0};
    size_t shown = Scanner_GetResults(buf, MAXSHOW);

    ImGui::BeginChild("results", ImVec2(0, 200), true);
    for (size_t i = 0; i < shown; ++i) {
        ImGui::PushID((int)i);

        bool frozen = Scanner_IsFrozen(buf[i].addr);
        if (ImGui::Checkbox("##frz", &frozen))
            Scanner_SetFreeze(buf[i].addr, buf[i].value, frozen);
        ImGui::SameLine();
        ImGui::Text("%llX = %d", (unsigned long long)buf[i].addr, buf[i].value);

        ImGui::SameLine();
        ImGui::SetNextItemWidth(90);
        ImGui::InputInt("##set", &editVal[i], 0, 0);
        ImGui::SameLine();
        if (ImGui::Button("Set")) {
            Scanner_Write(buf[i].addr, editVal[i]);
            if (Scanner_IsFrozen(buf[i].addr))
                Scanner_SetFreeze(buf[i].addr, editVal[i], true);
        }
        ImGui::SameLine();
        if (ImGui::Button("Watch")) {            // Find what accesses this address
            AccessWatch_Start(buf[i].addr, 3);   // 3 = read/write
            sprintf_s(status, "Watching %llX", (unsigned long long)buf[i].addr);
        }

        ImGui::PopID();
    }
    if (shown == 0) ImGui::TextUnformatted("(no results)");
    ImGui::EndChild();

    // --- Access watch panel ---
    ImGui::Separator();
    ImGui::TextUnformatted("Find What Accesses (AOB groundwork)");

    bool watching = AccessWatch_IsActive();
    if (watching) {
        ImGui::TextColored(ImVec4(0.4f,1,0.4f,1), "WATCHING - now change/use the value in-game");
        if (ImGui::Button("Stop Watch")) AccessWatch_Stop();
        ImGui::SameLine();
        if (ImGui::Button("Clear Hits")) AccessWatch_Clear();
    } else {
        ImGui::TextDisabled("Press 'Watch' on a result, then act in-game.");
    }

    const size_t MAXHITS = 64;
    static AccessHit hits[MAXHITS];
    size_t nh = AccessWatch_GetHits(hits, MAXHITS);

    ImGui::BeginChild("hits", ImVec2(0, 160), true);
    for (size_t i = 0; i < nh; ++i) {
        AccessHit& h = hits[i];
        uintptr_t rva = (h.moduleBase && h.insnAddr >= h.moduleBase)
                        ? (h.insnAddr - h.moduleBase) : 0;
        ImGui::Text("%s+%llX  (hits:%u)",
                    h.moduleName[0] ? h.moduleName : "?",
                    (unsigned long long)rva, h.hitCount);

        // opcode byte preview (AOB pattern source)
        char line[80]; int p = 0;
        for (int b = 0; b < 12 && p < (int)sizeof(line) - 4; ++b)
            p += sprintf_s(line + p, sizeof(line) - p, "%02X ", h.bytes[b]);
        ImGui::SameLine();
        ImGui::TextDisabled("%s", line);
    }
    if (nh == 0) ImGui::TextUnformatted("(no accesses captured yet)");
    ImGui::EndChild();

    ImGui::TextDisabled("module+RVA stays the same across restarts; bytes -> AOB pattern.");
}
