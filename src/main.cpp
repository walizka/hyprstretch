// hyprstretch: stretch window contents during resize animations (picom-style)
#include <hyprland/src/plugins/PluginAPI.hpp>
#include <hyprland/src/render/ElementRenderer.hpp>
#include <hyprland/src/render/Context.hpp>
#include <hyprland/src/desktop/view/window/Window.hpp>
#include <hyprland/src/protocols/core/Compositor.hpp>

inline HANDLE         PHANDLE = nullptr;
inline CFunctionHook* g_pUVHook = nullptr;

using origCalcUV = void (*)(void*, Render::CRenderContext&, PHLWINDOW, SP<CWLSurfaceResource>, PHLMONITOR, bool, const Vector2D&, const Vector2D&, bool);

static void hkCalculateUVForSurface(void* thisptr, Render::CRenderContext& ctx, PHLWINDOW pWindow, SP<CWLSurfaceResource> pSurface, PHLMONITOR pMonitor, bool main,
                                    const Vector2D& projSize, const Vector2D& projSizeUnscaled, bool fixMisalignedFSV1) {
    ((origCalcUV)g_pUVHook->m_original)(thisptr, ctx, pWindow, pSurface, pMonitor, main, projSize, projSizeUnscaled, fixMisalignedFSV1);

    // While the window size is animating, Hyprland crops (or edge-extends) the
    // client buffer to the animated box. Instead, map the whole buffer onto the
    // box, so the contents scale with the window like picom does.
    if (!main || !pWindow || !pSurface)
        return;
    if (!pWindow->sizeAnimation()->isBeingAnimated())
        return;
    if (pSurface->m_current.viewport.hasSource)
        return; // app-provided crop, leave it alone

    ctx.m_data.primarySurfaceUVTopLeft     = Vector2D(-1, -1);
    ctx.m_data.primarySurfaceUVBottomRight = Vector2D(-1, -1);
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

    return {"hyprstretch", "Stretch window contents during resize animations", "walizka", "0.3"};
}

APICALL EXPORT void PLUGIN_EXIT() {
    ;
}
