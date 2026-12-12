// hyprstretch: stretch window contents during resize animations (picom-style)
#include <hyprland/src/plugins/PluginAPI.hpp>
#include <unordered_map>
#include <algorithm>
#include <cmath>
#include <hyprland/src/render/ElementRenderer.hpp>
#include <hyprland/src/render/Context.hpp>
#include <hyprland/src/desktop/view/window/Window.hpp>
#include <hyprland/src/desktop/view/window/WindowPresentation.hpp>
#include <hyprland/src/protocols/core/Compositor.hpp>

inline HANDLE         PHANDLE = nullptr;
inline CFunctionHook* g_pUVHook = nullptr;

using origCalcUV = void (*)(void*, Render::CRenderContext&, PHLWINDOW, SP<CWLSurfaceResource>, PHLMONITOR, bool, const Vector2D&, const Vector2D&, bool);

// Size of each window the last time it was not animating ("settled").
static std::unordered_map<const void*, Vector2D> g_settled;

static double axisRegion(double S, double V, double G) {
    // S = settled size, V = current animated size, G = goal size.
    // Early in the animation we show the content at its settled scale
    // (picom: old image stretched to the box), then ease back to 1:1.
    if (std::abs(G - S) < 1.0)
        return V;
    double w = std::clamp((V - S) / (G - S), 0.0, 1.0);
    w        = w * w * w * w;
    return S + (V - S) * w;
}

static void hkCalculateUVForSurface(void* thisptr, Render::CRenderContext& ctx, PHLWINDOW pWindow, SP<CWLSurfaceResource> pSurface, PHLMONITOR pMonitor, bool main,
                                    const Vector2D& projSize, const Vector2D& projSizeUnscaled, bool fixMisalignedFSV1) {
    ((origCalcUV)g_pUVHook->m_original)(thisptr, ctx, pWindow, pSurface, pMonitor, main, projSize, projSizeUnscaled, fixMisalignedFSV1);

    if (!main || !pWindow || !pSurface)
        return;

    if (pWindow->presentation().animatingIn())
        return; // open animation (popin), not a resize

    const auto& ANIM = pWindow->sizeAnimation();
    const void* KEY  = pWindow.get();

    if (!ANIM->isBeingAnimated()) {
        g_settled[KEY] = ANIM->value();
        return;
    }
    if (pSurface->m_current.viewport.hasSource)
        return; // app-provided crop, leave it alone

    const auto IT = g_settled.find(KEY);
    if (IT == g_settled.end())
        return;

    const Vector2D S    = IT->second;
    const Vector2D V    = ANIM->value();
    const Vector2D G    = ANIM->goal();
    const Vector2D SURF = pSurface->m_current.size;
    if (SURF.x < 1 || SURF.y < 1)
        return;

    const Vector2D REGION = {axisRegion(S.x, V.x, G.x), axisRegion(S.y, V.y, G.y)};

    ctx.m_data.primarySurfaceUVTopLeft     = Vector2D(0, 0);
    ctx.m_data.primarySurfaceUVBottomRight = Vector2D(REGION.x / SURF.x, REGION.y / SURF.y);
}

APICALL EXPORT std::string PLUGIN_API_VERSION() {
    return HYPRLAND_API_VERSION;
}

APICALL EXPORT PLUGIN_DESCRIPTION_INFO PLUGIN_INIT(HANDLE handle) {
    PHANDLE = handle;

    const std::string HASH = __hyprland_api_get_hash();
    if (HASH != __hyprland_api_get_client_hash()) {
        HyprlandAPI::addNotification(PHANDLE, "[hyprstretch] built for a different Hyprland version, rebuild it", CHyprColor{1.0, 0.2, 0.2, 1.0}, 8000);
        throw std::runtime_error("[hyprstretch] version mismatch");
    }

    auto fns = HyprlandAPI::findFunctionsByName(PHANDLE, "calculateUVForSurface");
    if (fns.empty()) {
        HyprlandAPI::addNotification(PHANDLE, "[hyprstretch] calculateUVForSurface not found", CHyprColor{1.0, 0.2, 0.2, 1.0}, 8000);
        throw std::runtime_error("[hyprstretch] hook target not found");
    }

    g_pUVHook = HyprlandAPI::createFunctionHook(PHANDLE, fns[0].address, (void*)&hkCalculateUVForSurface);
    if (!g_pUVHook || !g_pUVHook->hook())
        throw std::runtime_error("[hyprstretch] failed to hook");

    return {"hyprstretch", "Stretch window contents during resize animations", "walizka", "0.2"};
}

APICALL EXPORT void PLUGIN_EXIT() {
    ;
}
