//
//  PrimeText_Game.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"
#include "PvZ/PrimeText_Game.h"
#include "PvZ/ScaledApp.h"
#include "PvZ/PVZTypes.h"
#include "PvZ/PVZDB.h"
#include "PvZ/HotUIColors.h"
#include "PvZ/PrimeText_PotentialTypeface.h"
#include "SexyAppFramework/PrimeText/PrimeText.h"
#include "SexyAppFramework/EATech/EAText/1.09.07/include/EAText/EATextEffects.h"

/////////////// Fonts ///////////////

void PrimeText_Game::GenerateFontInstances()
{
    gPotentialTypefaceTypeMgr->Init(PVZDB::TABLE_HOTUI_FONTS);
    gPotentialTypefaceAliasTypeMgr->Init(PVZDB::TABLE_HOTUI_FONTS_ALIASES);
    PrimeText_PotentialTypefaceDictionary::SetDefaultTypeface("BLACK_26_HARDSHADOW");
    gHotUIColorMgr->Init(PVZDB::TABLE_HOTUI_COLORS);
    gHotUIColorAliasMgr->Init(PVZDB::TABLE_HOTUI_COLORS_ALIASES);
    HotUIColor_Dictionary::SetDefaultColor("Black");
    Typeface_CafeteriaBlack_16 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("BLACK_16");
    Typeface_CafeteriaBlack_18 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("BLACK_18");
    Typeface_CafeteriaBlack_19_ThickOutline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("BLACK_19_THICKOUTLINE");
    Typeface_CafeteriaBlack_20 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("BLACK_20");
    Typeface_CafeteriaBlack_22 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("BLACK_22");
    Typeface_CafeteriaBlack_22_Shaded = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("BLACK_22_SHADED");
    Typeface_CafeteriaBlack_22_HardShadow = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("BLACK_22_HARDSHADOW");
    Typeface_CafeteriaBlack_22_ThickOutline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("BLACK_22_THICKOUTLINE");
    Typeface_CafeteriaBlack_32_ThickOutline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("BLACK_32_THICKOUTLINE");
    Typeface_CafeteriaBlack_24_Shaded = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("BLACK_24_SHADED");
    Typeface_CafeteriaBlack_24_HardShadow = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("BLACK_24_HARDSHADOW");
    Typeface_CafeteriaBlack_26 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("BLACK_26");
    Typeface_CafeteriaBlack_26_Outline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("BLACK_26_OUTLINE");
    Typeface_CafeteriaBlack_26_HardShadow = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("BLACK_26_HARDSHADOW");
    Typeface_CafeteriaBlack_26_Shaded = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("BLACK_26_SHADED");
    Typeface_CafeteriaBlack_28_Outline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("BLACK_28_OUTLINE");
    Typeface_FZKaTong_22 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("KATONG_22");
    Typeface_FZKaTong_22_HardShadow = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("KATONG_22_HARDSHADOW");
    Typeface_FZKaTong_26 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("KATONG_26");
    Typeface_FZKaTong_28 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("KATONG_28");
    Typeface_FZKaTong_30 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("KATONG_30");
    Typeface_FZKaTong_30_HardShadow = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("KATONG_30_HARDSHADOW");
    Typeface_FZKaTong_42_BlackOutline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("KATONG_42_OUTLINE");
    Typeface_FZKaTong_32 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("KATONG_32");
    Typeface_FZKaTong_36 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("KATONG_36");
    Typeface_FZKaTong_40 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("KATONG_40");
    Typeface_FZKaTong_42_HardShadow = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("KATONG_42_HARDSHADOW");
    Typeface_FZKaTong_42 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("KATONG_42");
    Typeface_FZShaoEr_16 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_16");
    Typeface_FZShaoEr_18 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_18");
    Typeface_FZShaoEr_20 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_20");
    Typeface_FZShaoEr_20_Outline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_20_OUTLINE");
    Typeface_FZShaoEr_22 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_22");
    Typeface_FZShaoEr_22_Shaded = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_22_SHADED");
    Typeface_FZShaoEr_22_HardShadow = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_22_HARDSHADOW");
    Typeface_FZShaoEr_22_ThickOutline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_22_THICKOUTLINE");
    Typeface_FZShaoEr_24_HardShadow = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_24_HARDSHADOW");
    Typeface_FZShaoEr_24_Outline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_24_OUTLINE");
    Typeface_FZShaoEr_24_Navy_Outline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_24_NAVYOUTLINE");
    Typeface_FZShaoEr_26 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_26");
    Typeface_FZShaoEr_26_Outline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_26_OUTLINE");
    Typeface_FZShaoEr_26_ThickOutline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_26_THICKOUTLINE");
    Typeface_FZShaoEr_26_HardShadow = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_26_HARDSHADOW");
    Typeface_FZShaoEr_26_Shaded = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_26_SHADED");
    Typeface_FZShaoEr_28 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_28");
    Typeface_FZShaoEr_28_Outline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_28_OUTLINE");
    Typeface_FZShaoEr_28_ThickOutline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_28_THICKOUTLINE");
    Typeface_FZShaoEr_28_HardShadow = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_28_HARDSHADOW");
    Typeface_FZShaoEr_32_Shaded = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_32_SHADED");
    Typeface_FZShaoEr_32_ThickOutline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_32_THICKOUTLINE");
    Typeface_FZShaoEr_32_HardShadow = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_32_HARDSHADOW");
    Typeface_FZShaoEr_32 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_32");
    Typeface_FZShaoEr_34_ThickOutline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_34_THICKOUTLINE");
    Typeface_FZShaoEr_34_HardShadow = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_34_HARDSHADOW");
    Typeface_FZShaoEr_36_ThickOutline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_36_THICKOUTLINE");
    Typeface_FZShaoEr_40_Outline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_40_OUTLINE");
    Typeface_FZShaoEr_40_ThickOutline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_40_THICKOUTLINE");
    Typeface_FZShaoEr_60 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("SHAOER_60");
    Typeface_FZCuYuan_12 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("CUYUAN_12");
    Typeface_FZCuYuan_12_Outline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("CUYUAN_12_OUTLINE");
    Typeface_FZCuYuan_16 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("CUYUAN_16");
    Typeface_FZCuYuan_16_Outline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("CUYUAN_16_OUTLINE");
    Typeface_FZCuYuan_16_ThickOutline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("CUYUAN_16_THICKOUTLINE");
    Typeface_FZCuYuan_18 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("CUYUAN_18");
    Typeface_FZCuYuan_19_HardShadow = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("CUYUAN_19_HARDSHADOW");
    Typeface_FZCuYuan_19_Outline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("CUYUAN_19_OUTLINE");
    Typeface_FZCuYuan_20 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("CUYUAN_20");
    Typeface_FZCuYuan_20_HardShadow = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("CUYUAN_20_HARDSHADOW");
    Typeface_FZCuYuan_24 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("CUYUAN_24");
    Typeface_FZCuYuan_24_ThickOutline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("CUYUAN_24_THICKOUTLINE");
    Typeface_FZCuYuan_26 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("CUYUAN_26");
    Typeface_FZCuYuan_26_Outline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("CUYUAN_26_OUTLINE");
    Typeface_FZCuYuan_26_HardShadow = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("CUYUAN_26_HARDSHADOW");
    Typeface_FZCuYuan_26_Shaded = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("CUYUAN_26_SHADED");
    Typeface_FZCuYuan_28 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("CUYUAN_28");
    Typeface_FZCuYuan_32_HardShadow = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("CUYUAN_32_HARDSHADOW");
    Typeface_FZCuYuan_32 = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("CUYUAN_32");
    Typeface_FZCuYuan_32_ThickOutline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("CUYUAN_32_THICKOUTLINE");
    Typeface_FZCuYuan_40_ThickOutline = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("CUYUAN_40_THICKOUTLINE");
    Typeface_FZCuYuan_46_HardShadow = PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface("CUYUAN_46_HARDSHADOW");
}

int PrimeText_Game::ScaleFont(int size)
{
    float scaled = ((ScaledApp*)Sexy::gSexyApp)->GetUIScaleAmount() * size;
    if (scaled <= 9.0f)
        scaled = 9.0f;
    return scaled;
}

/////////////// Effects ///////////////

void PrimeText_Game::GenerateFontEffects()
{
    {
        EA::Text::EffectsState es;
        es.SetGlyphColor(0xFF000000);
        es.SetGlyphOffset(0, 0);
        es.DrawGlyph();
        es.ApplyBoxBlur(2.0f, 1.1f, 2);
        es.Merge();
        es.Clear();
        es.SetGlyphColor(0xFF000000);
        es.SetGlyphBrush(0, 3, 0.5f, 1.0f);
        es.DrawGlyphSmearOutline();
        es.Merge();
        es.Clear();
        es.SetGlyphColor(0xFFFFFFFF);
        es.SetGlyphOffset(0, 0);
        es.DrawGlyph();
        es.Merge();
        es.SetGlyphHSpace(1, 0);
        Sexy::PrimeText::Instance()->Font_AddUserEffect(FONT_EFFECT_SEED_COST, es.mInstructionList, es.mInstructionListSize);
    }
    {
        EA::Text::EffectsState es;
        es.SetGlyphColor(0xFFFFFFFF);
        es.SetGlyphBrush(0, 3, 0.5f, 1.0f);
        es.DrawGlyphSmearOutline();
        es.Merge();
        es.Clear();
        es.SetGlyphColor(0xFF000000);
        es.SetGlyphOffset(0, 0);
        es.DrawGlyph();
        es.Merge();
        es.SetGlyphHSpace(1, 0);
        Sexy::PrimeText::Instance()->Font_AddUserEffect(FONT_EFFECT_INVERSE_OUTLINE, es.mInstructionList, es.mInstructionListSize);
    }
    {
        EA::Text::EffectsState es;
        int size = ScaleFont(8);
        es.SetExpansion(UI_S(8), UI_S(8));
        es.SetGlyphColor(0xFF003733);
        es.SetGlyphBrush(0, size + 1, 0.9f, 1.0f);
        es.DrawGlyphSmearOutline();
        es.Merge();
        es.Clear();
        es.SetGlyphColor(Color_Horror_Green.ToInt());
        es.SetGlyphOffset(0, 0);
        es.DrawGlyph();
        es.Merge();
        es.SetGlyphHSpace(1, 0);
        Sexy::PrimeText::Instance()->Font_AddUserEffect(FONT_EFFECT_HORROR, es.mInstructionList, es.mInstructionListSize);
    }
    {
        EA::Text::EffectsState es;
        int size = ScaleFont(14);
        es.SetGlyphColor(0xFFFFFFFF);
        es.SetGlyphBrush(0, size + 1, 0.9f, 1.0f);
        es.DrawGlyphSmearOutline();
        es.Merge();
        es.Clear();
        es.SetGlyphColor(Color_Horror_Green.ToInt());
        es.SetGlyphOffset(0, 0);
        es.DrawGlyph();
        es.Merge();
        es.SetGlyphHSpace(1, 0);
        Sexy::PrimeText::Instance()->Font_AddUserEffect(FONT_EFFECT_HORROR_SMALLER, es.mInstructionList, es.mInstructionListSize);
    }
    {
        EA::Text::EffectsState es;
        es.SetGlyphColor(0);
        es.SetGlyphBrush(0, UI_S(9) + 1, 0.9f, 1.0f);
        es.DrawGlyphSmearOutline();
        es.Merge();
        es.Clear();
        es.SetGlyphColor(0xFFFFFFFF);
        es.SetGlyphOffset(0, 0);
        es.DrawGlyph();
        es.Merge();
        es.SetGlyphHSpace(1, 0);
        Sexy::PrimeText::Instance()->Font_AddUserEffect(FONT_EFFECT_HORROR_BLACK_OUTLINE, es.mInstructionList, es.mInstructionListSize);
    }
    {
        EA::Text::EffectsState es;
        es.SetGlyphColor(0xFF000000);
        es.SetGlyphBrush(0, UI_S(2) + 1, 0.7f, 1.0f);
        es.DrawGlyphSmearOutline();
        es.Merge();
        es.Clear();
        es.SetGlyphColor(0xFF000000);
        es.SetGlyphOffset(UI_S(1.25), UI_S(2.2));
        es.DrawGlyph();
        es.Merge();
        es.Clear();
        es.SetGlyphColor(0xFFFFFFFF);
        es.SetGlyphOffset(0, 0);
        es.DrawGlyph();
        es.Merge();
        es.SetGlyphHSpace(1, 0);
        Sexy::PrimeText::Instance()->Font_AddUserEffect(FONT_EFFECT_HARD_SHADOW, es.mInstructionList, es.mInstructionListSize);
    }
    {
        EA::Text::EffectsState es;
        es.SetGlyphMinAlpha(8);
        es.SetGlyphColor(0xFF000000);
        es.SetGlyphBrush(0, UI_S(2) + 1, 0.8f, 1.0f);
        es.DrawGlyphSmearOutline();
        es.Merge();
        es.Clear();
        es.SetGlyphColor(0x80000000);
        es.SetGlyphOffset(UI_S(1.9), UI_S(2.7));
        es.DrawGlyph();
        es.Merge();
        es.Clear();
        es.SetGlyphColor(0xFFFFFFFF);
        es.SetGlyphOffset(0, 0);
        es.DrawGlyph();
        es.Merge();
        es.SetGlyphHSpace(1, 0);
        Sexy::PrimeText::Instance()->Font_AddUserEffect(FONT_EFFECT_THICK_OUTLINE, es.mInstructionList, es.mInstructionListSize);
    }
    {
        EA::Text::EffectsState es;
        es.SetGlyphColor(0xFF000000);
        es.SetGlyphBrush(0, UI_S(2) + 1, 0.7f, 1.0f);
        es.DrawGlyphSmearOutline();
        es.Merge();
        es.Clear();
        es.SetGlyphColor(0xFF000000);
        es.SetGlyphOffset(UI_S(0.8), UI_S(1));
        es.DrawGlyph();
        es.Merge();
        es.Clear();
        es.SetGlyphColor(0xFFFFFFFF);
        es.SetGlyphOffset(0, 0);
        es.DrawGlyph();
        es.Merge();
        es.SetGlyphHSpace(1, 0);
        Sexy::PrimeText::Instance()->Font_AddUserEffect(FONT_EFFECT_OUTLINE_LITE_SHADOW, es.mInstructionList, es.mInstructionListSize);
    }
    {
        EA::Text::EffectsState es;
        es.SetGlyphColor(0xFFFFFFFF);
        es.SetGlyphBrush(0, UI_S(2) + 1, 0.7f, 1.0f);
        es.DrawGlyphBrushOutline();
        es.Merge();
        es.Clear();
        es.SetGlyphColor(0xFF0000FF);
        es.SetGlyphOffset(0, 0);
        es.DrawGlyph();
        es.Merge();
        es.SetGlyphHSpace(1, 0);
        Sexy::PrimeText::Instance()->Font_AddUserEffect(FONT_EFFECT_OUTLINE_RED_SHADOW, es.mInstructionList, es.mInstructionListSize);
    }
    {
        EA::Text::EffectsState es;
        es.SetGlyphColor(0xFFFFFFFF);
        es.SetGlyphBrush(0, UI_S(2) + 1, 0.7f, 1.0f);
        es.DrawGlyphBrushOutline();
        es.Merge();
        es.Clear();
        es.SetGlyphColor(0xFF8C7100);
        es.SetGlyphOffset(0, 0);
        es.DrawGlyph();
        es.Merge();
        es.SetGlyphHSpace(1, 0);
        Sexy::PrimeText::Instance()->Font_AddUserEffect(FONT_EFFECT_OUTLINE_NAVY_SHADOW, es.mInstructionList, es.mInstructionListSize);
    }
}
