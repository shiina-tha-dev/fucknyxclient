//
// Created by vastrakai on 6/29/2024.
//

#include "ClickGui.hpp"

#include <Features/Events/MouseEvent.hpp>
#include <Features/Events/KeyEvent.hpp>
#include <Features/GUI/ModernDropdown.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>

#include <Hook/Hooks/ClientInstanceHooks/GrabMouseHook.hpp> // wuwuwuuwww

static bool lastMouseState = false;
static bool isPressingShift = false;
static ModernGui modernGui = ModernGui();


void ClickGui::onEnable()
{
    auto ci = ClientInstance::get();
    if (!ci) { mEnabled = mWantedState = false; return; }
    lastMouseState = !ci->getMouseGrabbed();

    //ci->releaseMouse();
    GrabMouseHook::ShitNow = true;

    gFeatureManager->mDispatcher->listen<MouseEvent, &ClickGui::onMouseEvent>(this);
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &ClickGui::onBaseTickEvent>(this);
    gFeatureManager->mDispatcher->listen<KeyEvent, &ClickGui::onKeyEvent, nes::event_priority::FIRST>(this);
}

void ClickGui::onDisable()
{
    gFeatureManager->mDispatcher->deafen<MouseEvent, &ClickGui::onMouseEvent>(this);
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &ClickGui::onBaseTickEvent>(this);
    gFeatureManager->mDispatcher->deafen<KeyEvent, &ClickGui::onKeyEvent>(this);

    if (shit) {
        shit = false;
        return;
    }

    if (auto* ci = ClientInstance::get()) {
        ci->setDisableInput(false);
        if (lastMouseState) ci->grabMouse();
    }
    GrabMouseHook::ShitNow = false;
}

void ClickGui::onWindowResizeEvent(WindowResizeEvent& event)
{
    modernGui.onWindowResizeEvent(event); // are you okay in the head 😭
}


void ClickGui::onMouseEvent(MouseEvent& event)
{
    event.mCancelled = true;
}

void ClickGui::onKeyEvent(KeyEvent& event)
{
    if (event.mKey == VK_ESCAPE) {
        if (!modernGui.isBinding && event.mPressed) this->toggle();
        event.mCancelled = true;
    }

    // Consume all key events to prevent unintended module toggles
    if (modernGui.isBinding) {
        event.mCancelled = true;
        return;
    }

    if (event.mKey == VK_SHIFT && event.mPressed) {
        isPressingShift = true;
        event.mCancelled = true;
    }
    else {
        isPressingShift = false;
    }
}
void ClickGui::onBaseTickEvent(BaseTickEvent& event)
{
    auto* ci = ClientInstance::get();
    if (!ci) return;
    ci->setDisableInput(true);
    if (lastMouseState) {
        ci->releaseMouse();
    }

}

float ClickGui::getEaseAnim(EasingUtil ease, int mode) {
    switch (mode) {
    case 0: return ease.easeOutExpo(); break;
    case 1: return mEnabled ? ease.easeOutElastic() : ease.easeOutBack(); break;
    default: return ease.easeOutExpo(); break;
    }

}

void ClickGui::onRenderEvent(RenderEvent& event)
{
    static float animation = 0;
    static int styleMode = 0; // Ease enum
    static int scrollDirection = 0;
    static char h[2] = { 0 };
    static EasingUtil inEase = EasingUtil();

    float delta = ImGui::GetIO().DeltaTime;

    this->mEnabled ? inEase.incrementPercentage(delta * mEaseSpeed.mValue / 10)
    : inEase.decrementPercentage(delta * 2 * mEaseSpeed.mValue / 10);
    float inScale = getEaseAnim(inEase, mAnimation.as<int>());
    if (inEase.isPercentageMax()) inScale = 0.996;
    if (mAnimation.mValue == ClickGuiAnimation::Zoom) inScale = MathUtils::clamp(inScale, 0.0f, 0.996);
    animation = MathUtils::lerp(0, 1, inEase.easeOutExpo());

    if (animation < 0.0001f) {
        return;
    }

    // Use IO to determine the scroll direction
    if (ImGui::GetIO().MouseWheel > 0) {
        scrollDirection = -1;
    }
    else if (ImGui::GetIO().MouseWheel < 0) {
        scrollDirection = 1;
    }
    else {
        scrollDirection = 0;
    }

    if (mStyle.mValue == ClickGuiStyle::Modern)
        modernGui.render(animation, inScale, scrollDirection, h, mBlurStrength.mValue, mMidclickRounding.mValue, isPressingShift);

    FontHelper::pushPrefFont(false, false, true);
    auto* drawList = ImGui::GetForegroundDrawList();
    const char* title = "fuck nyx";
    const auto size = ImGui::CalcTextSize(title);
    drawList->AddText(ImVec2((ImGui::GetIO().DisplaySize.x - size.x) * 0.5f, MathUtils::lerp(-35.f, 10.f, inScale)), IM_COL32(255, 255, 255, 255), title);
    FontHelper::popPrefFont();
}
