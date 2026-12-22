#pragma once
#include "../third_party/openvr/openvr.h"
struct Mask {
    HMODULE api{};
    vr::IVROverlay* overlay{};
    vr::VROverlayHandle_t applied{};
    int result=-1;
    void init(std::wstring server) {
        auto pos=server.find_last_of(L"\\/");
        if(_wcsicmp(server.substr(pos+1).c_str(),L"vrserver.exe")) return;
        auto path=server.substr(0,pos+1)+L"openvr_api.dll";
        api=LoadLibraryExW(path.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(!api) return;
        auto initFn=reinterpret_cast<decltype(&vr::VR_InitInternal2)>(GetProcAddress(api,"VR_InitInternal2"));
        auto get=reinterpret_cast<decltype(&vr::VR_GetGenericInterface)>(GetProcAddress(api,"VR_GetGenericInterface"));
        vr::EVRInitError error{};
        if(initFn && get && initFn(&error,vr::VRApplication_Background,nullptr) && !error)
            overlay=static_cast<vr::IVROverlay*>(get(vr::IVROverlay_Version,&error));
    }
    void set(bool folded) {
        if(!overlay) return;
        if(!folded) {
            if(applied) result=overlay->SetOverlayIntersectionMask(applied,nullptr,0);
            applied=0;
            return;
        }
        vr::VROverlayHandle_t h{};
        vr::HmdVector2_t size{};
        if((result=overlay->FindOverlay("valve.steam.gamepadui.keyboard",&h)) ||
           (result=overlay->GetOverlayMouseScale(h,&size))) return;
        vr::VROverlayIntersectionMaskPrimitive_t rect{};
        rect.m_Primitive.m_Rectangle={0,0,size.v[0]*19.5f/24,size.v[1]};
        result=overlay->SetOverlayIntersectionMask(h,&rect,1);
        if(!result) applied=h;
    }
    ~Mask() {
        set(false);
        if(api) {
            auto shutdown=reinterpret_cast<decltype(&vr::VR_ShutdownInternal)>(GetProcAddress(api,"VR_ShutdownInternal"));
            if(shutdown && overlay) shutdown();
            FreeLibrary(api);
        }
    }
};
