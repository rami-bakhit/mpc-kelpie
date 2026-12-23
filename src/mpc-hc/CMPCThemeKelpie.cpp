#include "stdafx.h"
#include "CMPCTheme.h"
#include "DpiHelper.h"
#include "KelpieCaptionButtons.h"
#include "mplayerc.h"
#include <VersionHelpersInternal.h>
#include <dwmapi.h>

//MPC-Kelpie: the MPC-Kelpie theme style. It is drawn by the Windows 11 style code (isWindows11Style) with its own
//palette: shades of turquoise only, without white, grey or beige. Light turquoise text on sea tinted surfaces in dark
//mode, dark turquoise text on pale turquoise surfaces in light mode, and a fixed turquoise accent instead of the
//Windows accent.
//InitializeKelpieColors follows CMPCTheme::InitializeWindows11Colors role by role, from the same Fluent tokens flattened
//over the Kelpie surfaces; when upstream changes the Windows 11 palette, the same change belongs here.

//as in CMPCTheme.cpp: token 0xAARRGGBB; per channel: s + (c - s) * a / 255, rounded
static COLORREF Flatten(DWORD token, COLORREF surface) {
    const int a = (token >> 24) & 0xFF;
    auto blend = [a](int c, int s) { return (BYTE)((s * 255 + (c - s) * a + 127) / 255); };
    return RGB(blend((token >> 16) & 0xFF, GetRValue(surface)), blend((token >> 8) & 0xFF, GetGValue(surface)), blend(token & 0xFF, GetBValue(surface)));
}

static COLORREF Opaque(DWORD token) {
    return RGB((token >> 16) & 0xFF, (token >> 8) & 0xFF, token & 0xFF);
}

//FluentDark with the Kelpie surfaces; text in light turquoise, and turquoise instead of the white of the fills and strokes
namespace KelpieDark {
    constexpr DWORD TextFillColorPrimary = 0xFFA5D5D5;
    constexpr DWORD TextFillColorSecondary = 0xFF76BFBF;
    constexpr DWORD TextFillColorTertiary = 0x87A5D5D5;
    constexpr DWORD TextFillColorDisabled = 0x5DA5D5D5;
    constexpr DWORD ControlFillColorDefault = 0x1676BFBF;
    constexpr DWORD ControlFillColorSecondary = 0x2176BFBF;
    constexpr DWORD ControlFillColorTertiary = 0x0D76BFBF;
    constexpr DWORD ControlFillColorDisabled = 0x1076BFBF;
    constexpr DWORD ControlStrongFillColorDefault = 0xD576BFBF;
    constexpr DWORD ControlStrongFillColorDisabled = 0x6176BFBF;
    constexpr DWORD ControlSolidFillColorDefault = 0xFF304648;
    constexpr DWORD SubtleFillColorSecondary = 0x1776BFBF;
    constexpr DWORD SubtleFillColorTertiary = 0x1076BFBF;
    constexpr DWORD ControlAltFillColorSecondary = 0x19000000;
    constexpr DWORD ControlAltFillColorTertiary = 0x1176BFBF;
    constexpr DWORD ControlStrokeColorDefault = 0x1D76BFBF;
    constexpr DWORD ControlStrokeColorSecondary = 0x2476BFBF;
    constexpr DWORD ControlStrokeColorOnAccentSecondary = 0x23000000;
    constexpr DWORD CardStrokeColorDefault = 0x19000000;
    constexpr DWORD ControlStrongStrokeColorDefault = 0xD576BFBF;
    constexpr DWORD ControlStrongStrokeColorDisabled = 0x3D76BFBF;
    constexpr DWORD AccentFillColorDisabled = 0x3D76BFBF;
    constexpr DWORD TextOnAccentFillColorDisabled = 0xCE76BFBF;
    constexpr DWORD SurfaceStrokeColorDefault = 0x3D76BFBF;
    constexpr DWORD SurfaceStrokeColorFlyout = 0x33000000;
    constexpr DWORD DividerStrokeColorDefault = 0x2176BFBF;
    constexpr DWORD FocusStrokeColorOuter = 0xFFA5D5D5;
    constexpr DWORD LayerFillColorDefault = 0xFF162629;
    constexpr DWORD SolidBackgroundFillColorBase = 0xFF0F1C1E;
    constexpr DWORD SolidBackgroundFillColorSecondary = 0xFF0C1719;
    constexpr DWORD SolidBackgroundFillColorQuarternary = 0xFF1C2E31;
    constexpr DWORD SolidBackgroundFillColorBaseAlt = 0xFF081113;
    constexpr DWORD SystemFillColorCriticalBackground = 0xFF442726;
}

//FluentLight with the Kelpie surfaces; text in dark turquoise, and turquoise instead of the black and white of the fills and strokes
namespace KelpieLight {
    constexpr DWORD TextFillColorPrimary = 0xFF1A3737;
    constexpr DWORD TextFillColorSecondary = 0xFF275353;
    constexpr DWORD TextFillColorTertiary = 0x8D1A3737;
    constexpr DWORD TextFillColorDisabled = 0x711A3737;
    constexpr DWORD TextOnAccentFillColorPrimary = 0xFFEBF5F5;
    constexpr DWORD ControlFillColorDefault = 0xFFE6F3F3;
    constexpr DWORD ControlFillColorSecondary = 0xFFDFEFEF;
    constexpr DWORD ControlFillColorTertiary = 0xFFDAEBEB;
    constexpr DWORD ControlStrongFillColorDefault = 0xD5367272;
    constexpr DWORD ControlStrongFillColorDisabled = 0x97367272;
    constexpr DWORD SubtleFillColorSecondary = 0x11367272;
    constexpr DWORD SubtleFillColorTertiary = 0x0C367272;
    constexpr DWORD ControlAltFillColorSecondary = 0x0D367272;
    constexpr DWORD ControlAltFillColorTertiary = 0x1C367272;
    constexpr DWORD ControlAltFillColorQuarternary = 0x2B367272;
    constexpr DWORD ControlStrokeColorDefault = 0x1C367272;
    constexpr DWORD ControlStrokeColorSecondary = 0x4C367272;
    constexpr DWORD ControlSolidFillColorDefault = 0xFFEBF5F5;
    constexpr DWORD ControlStrokeColorOnAccentSecondary = 0x66000000;
    constexpr DWORD CardStrokeColorDefault = 0x1C367272;
    constexpr DWORD ControlStrongStrokeColorDefault = 0xD5367272;
    constexpr DWORD ControlStrongStrokeColorDisabled = 0x66367272;
    constexpr DWORD AccentFillColorDisabled = 0x66367272;
    constexpr DWORD TextOnAccentFillColorDisabled = 0xFFEBF5F5;
    constexpr DWORD SurfaceStrokeColorDefault = 0x60367272;
    constexpr DWORD SurfaceStrokeColorFlyout = 0x1C367272;
    constexpr DWORD DividerStrokeColorDefault = 0x1C367272;
    constexpr DWORD FocusStrokeColorOuter = 0xFF1A3737;
    constexpr DWORD LayerFillColorDefault = 0xFFE3F0F0;
    constexpr DWORD SolidBackgroundFillColorBase = 0xFFD5E6E6;
    constexpr DWORD SolidBackgroundFillColorSecondary = 0xFFCCE0E0;
    constexpr DWORD SolidBackgroundFillColorTertiary = 0xFFEBF5F5;
    constexpr DWORD SolidBackgroundFillColorBaseAlt = 0xFFBBD6D6;
    constexpr DWORD SystemFillColorCritical = 0xFFC42B1C;
    constexpr DWORD SystemFillColorCriticalBackground = 0xFFFDE7E9;
}

//the MPC-Kelpie accent: the turquoise of the line under the logo in seven shades, AccentDark3 .. AccentLight3
void CMPCTheme::SetKelpieAccentColors() {
    AccentDark3 = RGB(16, 35, 35);
    AccentDark2 = RGB(26, 55, 55);
    AccentDark1 = RGB(39, 83, 83);
    Accent = RGB(54, 114, 114);
    AccentLight1 = RGB(73, 156, 156);
    AccentLight2 = RGB(118, 191, 191);
    AccentLight3 = RGB(165, 213, 213);
}

void CMPCTheme::InitializeKelpieColors() {
    InitializeWindows11Colors(); //every slot gets a value first, also one upstream adds later; the Kelpie palette then replaces them
    if (EffectiveThemeMode() == ModernThemeMode::DARK) {
        using namespace KelpieDark;
        drawThemedControls = true;
        //not a fluent token: fluent's control strokes nearly vanish without mica behind them, and even the surface stroke
        //left buttons, combo boxes and text boxes hard to make out, so their frames use this
        constexpr DWORD ControlStrokeColorVisible = 0x6276BFBF;

        const COLORREF base = Opaque(SolidBackgroundFillColorBase);
        const COLORREF layer = Flatten(LayerFillColorDefault, base); //content surfaces sit one layer above the base

        MenuBGColor = Opaque(SolidBackgroundFillColorQuarternary);
        MenubarBGColor = base;
        WindowBGColor = base;
        ControlAreaBGColor = Opaque(SolidBackgroundFillColorSecondary);

        ContentBGColor = layer;
        PlaylistSelectedColor = Flatten(SubtleFillColorSecondary, ContentBGColor); //list selection is neutral, the accent goes on an indicator
        ContentSelectedColor = Opaque(ControlSolidFillColorDefault); //neutral selection as in explorer; only the light selection is the accent
        PlayerBGColor = layer; //player bars share the content layer so the seekbar stays flush with the toolbar

        MenuSelectedColor = Flatten(SubtleFillColorSecondary, MenuBGColor);
        MenubarSelectedBGColor = Flatten(SubtleFillColorSecondary, MenubarBGColor);
        MenuSeparatorColor = Flatten(DividerStrokeColorDefault, MenuBGColor);
        MenuItemDisabledColor = Flatten(TextFillColorDisabled, MenuBGColor);
        MainMenuBorderColor = Flatten(SurfaceStrokeColorFlyout, MenuBGColor);

        TextFGColor = Opaque(TextFillColorPrimary);
        PropPageCaptionFGColor = Opaque(TextFillColorPrimary);
        TextFGColorFade = Flatten(TextFillColorSecondary, base);
        ContentTextDisabledFGColorFade = Flatten(TextFillColorDisabled, ContentBGColor);
        ContentTextDisabledFGColorFade2 = Flatten(ControlStrongStrokeColorDisabled, ContentBGColor); //even more faded: no fainter text token, the disabled strong stroke is the nearest role

        SubmenuColor = Flatten(TextFillColorSecondary, MenuBGColor);

        WindowBorderColorLight = Flatten(SurfaceStrokeColorDefault, base);
        WindowBorderColorDim = Flatten(CardStrokeColorDefault, base);
        NoBorderColor = RGB(5, 11, 12); //seekbar frame
        GripperPatternColor = Flatten(ControlStrongStrokeColorDisabled, WindowBGColor); //gripper dots: a de-emphasised strong stroke

        ScrollBGColor = RGB(10, 20, 22); //unplayed part of the seekbar, also the scroll bar channel
        ScrollProgressColor = RGB(53, 122, 122); //played part, at least 3:1 against the unplayed part
        ScrollThumbColor = Flatten(ControlStrongFillColorDisabled, ScrollBGColor); //resting thumb: the dimmer of the two strong fills
        ScrollThumbHoverColor = Flatten(ControlStrongFillColorDefault, ScrollBGColor);
        ScrollThumbDragColor = Flatten(TextFillColorSecondary, ScrollBGColor); //dragged thumb: one step brighter than the hover fill
        ScrollButtonArrowColor = Flatten(TextFillColorSecondary, ScrollBGColor);
        ScrollButtonArrowClickColor = Flatten(TextFillColorTertiary, ScrollBGColor);
        ScrollButtonHoverColor = Flatten(SubtleFillColorSecondary, ScrollBGColor);
        ScrollButtonClickColor = Flatten(SubtleFillColorTertiary, ScrollBGColor);

        InlineEditBorderColor = Opaque(FocusStrokeColorOuter);
        TooltipBorderColor = Flatten(SurfaceStrokeColorDefault, MenuBGColor); //tooltips are filled with MenuBGColor

        GroupBoxBorderColor = Flatten(SurfaceStrokeColorDefault, WindowBGColor); //a notch stronger than fluent's own stroke, which nearly vanishes without mica behind it

        PlayerButtonHotColor = Flatten(SubtleFillColorSecondary, PlayerBGColor);
        PlayerButtonCheckedColor = Opaque(SolidBackgroundFillColorBaseAlt); //checked toolbar button: sunken onto the alternate base surface
        PlayerButtonClickedColor = Flatten(SubtleFillColorTertiary, PlayerBGColor);
        PlayerButtonBorderColor = Flatten(ControlStrokeColorDefault, PlayerBGColor);

        ButtonBorderOuterColor = Flatten(ControlStrokeColorVisible, WindowBGColor);
        ButtonBorderInnerColor = Flatten(ControlStrokeColorDefault, WindowBGColor);
        ButtonBorderSelectedKBFocusColor = Opaque(FocusStrokeColorOuter);
        ButtonBorderHoverKBFocusColor = Opaque(FocusStrokeColorOuter);
        ButtonBorderKBFocusColor = Opaque(FocusStrokeColorOuter);
        ButtonFillColor = Flatten(ControlFillColorDefault, WindowBGColor);
        ButtonFillHoverColor = Flatten(ControlFillColorSecondary, WindowBGColor);
        ButtonFillSelectedColor = Flatten(ControlFillColorTertiary, WindowBGColor);
        ButtonDisabledFGColor = Flatten(TextFillColorDisabled, WindowBGColor);

        CheckboxBorderColor = Flatten(ControlStrongStrokeColorDefault, WindowBGColor);
        CheckboxBGColor = Flatten(ControlAltFillColorSecondary, WindowBGColor);
        CheckboxBGHoverColor = Flatten(ControlAltFillColorTertiary, WindowBGColor);
        CheckboxDisabledBorderColor = Flatten(ControlStrongStrokeColorDisabled, WindowBGColor);
        CheckboxDisabledCheckedColor = Flatten(AccentFillColorDisabled, WindowBGColor); //fluent greys out the accent fill
        CheckboxDisabledGlyphColor = Flatten(TextOnAccentFillColorDisabled, CheckboxDisabledCheckedColor);

        ImageDisabledColor = Flatten(TextFillColorDisabled, WindowBGColor);

        SliderChannelColor = Flatten(ControlStrongFillColorDisabled, WindowBGColor); //dimmer than fluent's, or the turquoise fill would not stand out on it
        SliderThumbColor = Opaque(ControlSolidFillColorDefault); //fluent slider thumb: a solid disc with an accent dot
        SliderThumbBorderColor = Flatten(ControlStrokeColorSecondary, WindowBGColor);

        EditBorderColor = Flatten(ControlStrokeColorVisible, WindowBGColor);

        //the statistics and status bars stay a dark strip under the player bars, as in the Windows 11 dark style
        InfoBarBGColor = Opaque(SolidBackgroundFillColorBaseAlt);
        InfoBarTextColor = Opaque(TextFillColorSecondary);
        InfoBarBorderColor = InfoBarBGColor;

        TreeCtrlLineColor = Flatten(ControlStrongStrokeColorDisabled, ContentBGColor); //tree connector lines: a de-emphasised strong stroke
        TreeCtrlHoverColor = Flatten(SubtleFillColorSecondary, ContentBGColor);
        TreeCtrlFocusColor = Opaque(ControlSolidFillColorDefault); //selection, as ContentSelectedColor

        CheckColor = Opaque(TextFillColorPrimary);

        ColumnHeaderHotColor = Flatten(SubtleFillColorSecondary, ContentBGColor);

        StaticEtchedColor = Flatten(DividerStrokeColorDefault, WindowBGColor);

        ListCtrlDisabledBGColor = Flatten(ControlFillColorDisabled, ContentBGColor);
        ListCtrlGridColor = Flatten(DividerStrokeColorDefault, ContentBGColor);
        ListCtrlErrorColor = Opaque(SystemFillColorCriticalBackground); //drawn behind text, so the critical background rather than the critical fill
        HeaderCtrlGridColor = Flatten(DividerStrokeColorDefault, ContentBGColor);
        AudioSwitcherGridColor = Flatten(DividerStrokeColorDefault, ContentBGColor);

        TabCtrlBorderColor = Flatten(DividerStrokeColorDefault, WindowBGColor);
        TabCtrlInactiveColor = Flatten(ControlFillColorDefault, WindowBGColor);

        StatusBarBGColor = Opaque(SolidBackgroundFillColorSecondary);
        StatusBarSeparatorColor = Flatten(DividerStrokeColorDefault, StatusBarBGColor);

        ProgressBarBGColor = SliderChannelColor; //progress track

        SubresyncFadeText1 = Opaque(TextFillColorSecondary); //the faded texts are also drawn on the modified rows
        SubresyncFadeText2 = RGB(73, 156, 156);
        SubresyncActiveFadeText = Flatten(TextFillColorSecondary, ContentBGColor);
        SubresyncHLColor1 = Flatten(ControlStrongStrokeColorDisabled, ContentBGColor); //modified rows: a de-emphasised strong stroke
        SubresyncHLColor2 = Flatten(ControlFillColorSecondary, ContentBGColor); //adjusted rows: a control fill
        SubresyncGridSepColor = Flatten(ControlStrongStrokeColorDefault, ContentBGColor);

        SeekbarCurrentPositionColor = RGB(201, 255, 255); //position mark and volume percentage, at least 4.5:1 against the played part
        SeekbarChapterColor = RGB(180, 230, 230); //chapter marks, at least 3:1 against the played part except its shine
        SeekbarABColor = RGB(242, 13, 13);

        //mode independent in the Windows 10 palette
        ComboboxArrowColor = Opaque(TextFillColorSecondary);
        ComboboxArrowColorDisabled = Flatten(TextFillColorDisabled, ButtonFillColor);
        HeaderCtrlSortArrowColor = Opaque(TextFillColorSecondary);
        CloseHoverColor = Opaque(KelpieLight::SystemFillColorCritical); //windows 11 uses the same close red in both modes
        ClosePushColor = Flatten(ControlStrokeColorOnAccentSecondary, CloseHoverColor); //pressed close: the on-accent stroke darkens the red
        W10DarkThemeTitlebarBGColor = base;
        W10DarkThemeTitlebarInactiveBGColor = base; //windows 11 keeps the titlebar colour and dims the text when inactive
        W10DarkThemeTitlebarFGColor = Opaque(TextFillColorPrimary);
        W10DarkThemeTitlebarInactiveFGColor = Flatten(TextFillColorDisabled, base);
        W10DarkThemeTitlebarIconPenColor = Opaque(TextFillColorPrimary);
        W10DarkThemeTitlebarControlHoverBGColor = Flatten(SubtleFillColorSecondary, base);
        W10DarkThemeTitlebarInactiveControlHoverBGColor = Flatten(SubtleFillColorSecondary, base);
        W10DarkThemeTitlebarControlPushedBGColor = Flatten(SubtleFillColorTertiary, base);
        W10DarkThemeWindowBorderColor = Flatten(SurfaceStrokeColorDefault, base);
    } else {
        using namespace KelpieLight;
        drawThemedControls = true;

        const COLORREF base = Opaque(SolidBackgroundFillColorBase);
        const COLORREF layer = Flatten(LayerFillColorDefault, base); //content surfaces sit one layer above the base

        MenuBGColor = Opaque(SolidBackgroundFillColorTertiary);
        MenubarBGColor = base;
        WindowBGColor = base;
        ControlAreaBGColor = Opaque(SolidBackgroundFillColorSecondary);

        ContentBGColor = layer;
        PlaylistSelectedColor = Flatten(SubtleFillColorSecondary, ContentBGColor); //list selection is neutral, the accent goes on an indicator
        ContentSelectedColor = Opaque(SolidBackgroundFillColorBaseAlt); //neutral selection as in explorer; the light solid fill is white, so the alternate base is the nearest solid neutral
        PlayerBGColor = layer; //player bars share the content layer so the seekbar stays flush with the toolbar

        MenuSelectedColor = Flatten(SubtleFillColorSecondary, MenuBGColor); //darker than the menu, unlike the Windows 10 palette
        MenubarSelectedBGColor = Flatten(SubtleFillColorSecondary, MenubarBGColor);
        MenuSeparatorColor = Flatten(DividerStrokeColorDefault, MenuBGColor);
        MenuItemDisabledColor = Flatten(TextFillColorDisabled, MenuBGColor);
        MainMenuBorderColor = Flatten(SurfaceStrokeColorFlyout, MenuBGColor);

        TextFGColor = Flatten(TextFillColorPrimary, base);
        PropPageCaptionFGColor = TextFGColor; //the caption gradient starts at the neutral selection colour
        TextFGColorFade = Flatten(TextFillColorSecondary, base);
        ContentTextDisabledFGColorFade = Flatten(TextFillColorDisabled, ContentBGColor);
        ContentTextDisabledFGColorFade2 = Flatten(ControlStrongStrokeColorDisabled, ContentBGColor); //even more faded: no fainter text token, the disabled strong stroke is the nearest role

        SubmenuColor = Flatten(TextFillColorSecondary, MenuBGColor);

        WindowBorderColorLight = Flatten(SurfaceStrokeColorDefault, base);
        WindowBorderColorDim = Flatten(CardStrokeColorDefault, base);
        NoBorderColor = RGB(147, 185, 185); //seekbar frame
        GripperPatternColor = Flatten(ControlStrongStrokeColorDisabled, WindowBGColor); //gripper dots: a de-emphasised strong stroke

        ScrollBGColor = RGB(213, 230, 230); //unplayed part of the seekbar, also the scroll bar channel
        ScrollProgressColor = RGB(64, 136, 136); //played part, at least 3:1 against the unplayed part
        ScrollThumbColor = Flatten(ControlStrongFillColorDisabled, ScrollBGColor); //resting thumb: the dimmer of the two strong fills
        ScrollThumbHoverColor = Flatten(ControlStrongFillColorDefault, ScrollBGColor);
        ScrollThumbDragColor = Flatten(TextFillColorSecondary, ScrollBGColor); //dragged thumb: one step darker than the hover fill
        ScrollButtonArrowColor = Flatten(TextFillColorSecondary, ScrollBGColor);
        ScrollButtonArrowClickColor = Flatten(TextFillColorTertiary, ScrollBGColor);
        ScrollButtonHoverColor = Flatten(SubtleFillColorSecondary, ScrollBGColor);
        ScrollButtonClickColor = Flatten(SubtleFillColorTertiary, ScrollBGColor);

        InlineEditBorderColor = Flatten(FocusStrokeColorOuter, ContentBGColor);
        TooltipBorderColor = Flatten(SurfaceStrokeColorDefault, MenuBGColor); //tooltips are filled with MenuBGColor

        GroupBoxBorderColor = Flatten(DividerStrokeColorDefault, WindowBGColor);

        PlayerButtonHotColor = Flatten(SubtleFillColorSecondary, PlayerBGColor);
        PlayerButtonCheckedColor = Opaque(SolidBackgroundFillColorBaseAlt); //checked toolbar button: sunken onto the alternate base surface
        PlayerButtonClickedColor = Flatten(SubtleFillColorTertiary, PlayerBGColor);
        PlayerButtonBorderColor = Flatten(ControlStrokeColorDefault, PlayerBGColor);

        ButtonBorderOuterColor = Flatten(ControlStrokeColorSecondary, WindowBGColor);
        ButtonBorderInnerColor = Flatten(ControlStrokeColorDefault, WindowBGColor);
        ButtonBorderSelectedKBFocusColor = Flatten(FocusStrokeColorOuter, WindowBGColor);
        ButtonBorderHoverKBFocusColor = Flatten(FocusStrokeColorOuter, WindowBGColor);
        ButtonBorderKBFocusColor = Flatten(FocusStrokeColorOuter, WindowBGColor);
        ButtonFillColor = Flatten(ControlFillColorDefault, WindowBGColor);
        ButtonFillHoverColor = Flatten(ControlFillColorSecondary, WindowBGColor);
        ButtonFillSelectedColor = Flatten(ControlFillColorTertiary, WindowBGColor);
        ButtonDisabledFGColor = Flatten(TextFillColorDisabled, WindowBGColor);

        CheckboxBorderColor = Flatten(ControlStrongStrokeColorDefault, WindowBGColor);
        CheckboxBGColor = Flatten(ControlAltFillColorSecondary, WindowBGColor);
        CheckboxBGHoverColor = Flatten(ControlAltFillColorTertiary, WindowBGColor);
        CheckboxDisabledBorderColor = Flatten(ControlStrongStrokeColorDisabled, WindowBGColor);
        CheckboxDisabledCheckedColor = Flatten(AccentFillColorDisabled, WindowBGColor); //fluent greys out the accent fill
        CheckboxDisabledGlyphColor = Flatten(TextOnAccentFillColorDisabled, CheckboxDisabledCheckedColor);

        ImageDisabledColor = Flatten(TextFillColorDisabled, WindowBGColor);

        SliderChannelColor = Flatten(ControlStrongFillColorDisabled, WindowBGColor); //dimmer than fluent's, or the turquoise fill would not stand out on it
        SliderThumbColor = Opaque(ControlSolidFillColorDefault); //fluent slider thumb: a solid disc with an accent dot
        SliderThumbBorderColor = Flatten(ControlStrokeColorSecondary, WindowBGColor);

        EditBorderColor = Flatten(ControlStrokeColorSecondary, WindowBGColor); //text boxes have the stronger bottom stroke

        //a black strip under light toolbars looks out of place in windows 11, so the statistics and status bars join the player bars
        InfoBarBGColor = PlayerBGColor;
        InfoBarTextColor = Opaque(TextFillColorSecondary);
        InfoBarBorderColor = Flatten(DividerStrokeColorDefault, PlayerBGColor);

        TreeCtrlLineColor = Flatten(ControlStrongStrokeColorDisabled, ContentBGColor); //tree connector lines: a de-emphasised strong stroke
        TreeCtrlHoverColor = Flatten(SubtleFillColorSecondary, ContentBGColor);
        TreeCtrlFocusColor = Opaque(SolidBackgroundFillColorBaseAlt); //selection, as ContentSelectedColor

        CheckColor = TextFGColor; //only read by the Windows 10 check box images; the Windows 11 style draws its own with CheckboxGlyphColor

        ColumnHeaderHotColor = Flatten(SubtleFillColorSecondary, ContentBGColor);

        StaticEtchedColor = Flatten(DividerStrokeColorDefault, WindowBGColor);

        ListCtrlDisabledBGColor = Opaque(SolidBackgroundFillColorSecondary); //the light disabled fill is near white and vanishes over the layer, so a disabled list drops to the secondary surface
        ListCtrlGridColor = Flatten(DividerStrokeColorDefault, ContentBGColor);
        ListCtrlErrorColor = Opaque(SystemFillColorCriticalBackground); //drawn behind text, so the critical background rather than the critical fill
        HeaderCtrlGridColor = Flatten(DividerStrokeColorDefault, ContentBGColor);
        AudioSwitcherGridColor = Flatten(DividerStrokeColorDefault, ContentBGColor);

        TabCtrlBorderColor = Flatten(DividerStrokeColorDefault, WindowBGColor);
        TabCtrlInactiveColor = Flatten(ControlFillColorDefault, WindowBGColor);

        StatusBarBGColor = Opaque(SolidBackgroundFillColorSecondary);
        StatusBarSeparatorColor = Flatten(DividerStrokeColorDefault, StatusBarBGColor);

        ProgressBarBGColor = SliderChannelColor; //progress track

        SubresyncFadeText1 = Opaque(TextFillColorSecondary); //the faded texts are also drawn on the modified rows
        SubresyncFadeText2 = RGB(54, 114, 114);
        SubresyncActiveFadeText = Flatten(TextFillColorSecondary, ContentBGColor);
        SubresyncHLColor1 = Flatten(ControlStrongStrokeColorDisabled, ContentBGColor); //modified rows: a de-emphasised strong stroke
        SubresyncHLColor2 = Flatten(ControlAltFillColorQuarternary, ContentBGColor); //adjusted rows: the light control fills are near white and vanish over the layer, so the strongest alt fill stands in
        SubresyncGridSepColor = Flatten(ControlStrongStrokeColorDefault, ContentBGColor);

        SeekbarCurrentPositionColor = RGB(8, 17, 19); //position mark and volume percentage, at least 4.5:1 against the played part
        SeekbarChapterColor = RGB(12, 26, 27); //chapter marks, at least 3:1 against the played part except its shine
        SeekbarABColor = RGB(242, 13, 13);

        //mode independent in the Windows 10 palette, which draws these controls in dark mode only
        ComboboxArrowColor = Flatten(TextFillColorSecondary, ButtonFillColor);
        ComboboxArrowColorDisabled = Flatten(TextFillColorDisabled, ButtonFillColor);
        HeaderCtrlSortArrowColor = Flatten(TextFillColorSecondary, ContentBGColor);

        //mode independent in the Windows 10 palette; the titlebar slots are only drawn in dark mode
        CloseHoverColor = Opaque(SystemFillColorCritical); //windows 11 uses the same close red in both modes
        ClosePushColor = Flatten(ControlStrokeColorOnAccentSecondary, CloseHoverColor); //pressed close: the on-accent stroke darkens the red
        W10DarkThemeTitlebarBGColor = base;
        W10DarkThemeTitlebarInactiveBGColor = base;
        W10DarkThemeTitlebarFGColor = TextFGColor;
        W10DarkThemeTitlebarInactiveFGColor = Flatten(TextFillColorDisabled, base);
        W10DarkThemeTitlebarIconPenColor = Opaque(TextOnAccentFillColorPrimary); //only drawn on the close red
        W10DarkThemeTitlebarControlHoverBGColor = Flatten(SubtleFillColorSecondary, base);
        W10DarkThemeTitlebarInactiveControlHoverBGColor = Flatten(SubtleFillColorSecondary, base);
        W10DarkThemeTitlebarControlPushedBGColor = Flatten(SubtleFillColorTertiary, base);
        W10DarkThemeWindowBorderColor = Flatten(SurfaceStrokeColorDefault, base);
    }
    ApplyAccentColors();
    //the glyph on the accent fill is black or white there
    CheckboxGlyphColor = EffectiveThemeMode() == ModernThemeMode::DARK ? Opaque(KelpieDark::SolidBackgroundFillColorBaseAlt) : Opaque(KelpieLight::TextOnAccentFillColorPrimary);
}

//the title bar, its text and the window border are drawn by windows; from windows 11 (build 22000) dwm takes their
//colours from the window, so in the Kelpie style every window gets the Kelpie ones, and in any other the system's back.
//called where upstream sets the dark frame: when a window is created and when the theme changes
void CMPCTheme::ApplyKelpieFrameColors(HWND hWnd) {
    if (!hWnd || !IsWindowsVersionOrGreaterBuild(10, 0, 22000)) {
        return;
    }
    //DWMWA_BORDER_COLOR, DWMWA_CAPTION_COLOR, DWMWA_TEXT_COLOR and DWMWA_COLOR_DEFAULT, for sdks that predate them
    constexpr DWORD dwmBorderColor = 34, dwmCaptionColor = 35, dwmTextColor = 36;
    constexpr COLORREF dwmColorDefault = 0xFFFFFFFF;
    const bool kelpie = AppIsThemeLoaded() && EffectiveThemeStyle() == ModernThemeStyle::KELPIE;
    //first, as the Windows App SDK also sets the colours of the title bar
    const KelpieCaptionColors buttons = {
        W10DarkThemeTitlebarBGColor, W10DarkThemeTitlebarFGColor, W10DarkThemeTitlebarInactiveFGColor,
        W10DarkThemeTitlebarControlHoverBGColor, W10DarkThemeTitlebarControlPushedBGColor
    };
    SetKelpieCaptionButtonColors(hWnd, kelpie ? &buttons : nullptr);

    const COLORREF caption = kelpie ? W10DarkThemeTitlebarBGColor : dwmColorDefault; //the menu bar has the same colour
    const COLORREF text = kelpie ? W10DarkThemeTitlebarFGColor : dwmColorDefault;
    const COLORREF border = kelpie ? W10DarkThemeWindowBorderColor : dwmColorDefault;
    DwmSetWindowAttribute(hWnd, dwmCaptionColor, &caption, sizeof(caption));
    DwmSetWindowAttribute(hWnd, dwmTextColor, &text, sizeof(text));
    DwmSetWindowAttribute(hWnd, dwmBorderColor, &border, sizeof(border));
}

//dots in the bottom right corner of a size grip or a status bar, windows draws them in grey
void CMPCTheme::DrawKelpieSizeGrip(HWND hWnd, HDC hDC) {
    DpiHelper dpi;
    dpi.Override(hWnd);
    const int dot = dpi.ScaleX(2);
    const int step = dot + dpi.ScaleFloorX(1);
    RECT rc;
    ::GetClientRect(hWnd, &rc);
    const int right = rc.right - dpi.ScaleX(2), bottom = rc.bottom - dpi.ScaleX(2);
    HBRUSH brush = ::CreateSolidBrush(GripperPatternColor);
    for (int row = 0; row < 3; row++) {
        for (int column = 0; column < 3 - row; column++) {
            const RECT rcDot = { right - column * step - dot, bottom - row * step - dot, right - column * step, bottom - row * step };
            ::FillRect(hDC, &rcDot, brush);
        }
    }
    ::DeleteObject(brush);
}

static LRESULT CALLBACK KelpieSizeGripProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR) {
    if (message == WM_NCDESTROY) {
        ::RemoveWindowSubclass(hWnd, KelpieSizeGripProc, id);
    } else if ((message == WM_PAINT || message == WM_PRINTCLIENT) && AppNeedsThemedControls()
               && CMPCTheme::EffectiveThemeStyle() == CMPCTheme::ModernThemeStyle::KELPIE) {
        if (wParam) {
            CMPCTheme::DrawKelpieSizeGrip(hWnd, (HDC)wParam);
        } else {
            PAINTSTRUCT ps;
            CMPCTheme::DrawKelpieSizeGrip(hWnd, ::BeginPaint(hWnd, &ps));
            ::EndPaint(hWnd, &ps);
        }
        return 0;
    }
    return ::DefSubclassProc(hWnd, message, wParam, lParam);
}

//the size grip of a resizable dialog; the style is checked when it paints, so it follows a change of the theme
void CMPCTheme::ThemeKelpieSizeGrip(HWND hDialog) {
    HWND hGrip = nullptr;
    while ((hGrip = ::FindWindowExW(hDialog, hGrip, WC_SCROLLBARW, nullptr)) != nullptr) {
        if (::GetWindowLongPtrW(hGrip, GWL_STYLE) & (SBS_SIZEGRIP | SBS_SIZEBOX)) {
            ::SetWindowSubclass(hGrip, KelpieSizeGripProc, 1, 0);
        }
    }
}
