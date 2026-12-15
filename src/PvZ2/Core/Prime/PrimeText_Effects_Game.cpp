//
//  PrimeText_Effects_Game.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"
#include "PvZ/PrimeText_Effects_Game.h"
#include "PvZ/PrimeText_Game.h"
#include "PvZ/ScaledApp.h"
#include "SexyAppFramework/PrimeText/PrimeText.h"
#include "SexyAppFramework/EATech/EAText/1.09.07/include/EAText/EATextEffects.h"

/////////////// Effects ///////////////

void PrimeText_Effects_Game::GenerateFontEffects()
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
        int size = PrimeText_Game::ScaleFont(8);
        es.SetExpansion(UI_S(8), UI_S(8));
        es.SetGlyphColor(0xFFFFFFFF);
        es.SetGlyphBrush(0, size + 1, 0.9f, 1.0f);
        es.DrawGlyphSmearOutline();
        es.Merge();
        es.Clear();
        es.SetGlyphColor(((PrimeText_Game::Color_Horror_Green.ToInt() << 16) & 0xFF0000) | (PrimeText_Game::Color_Horror_Green.ToInt() & 0xFF00FF00) | ((PrimeText_Game::Color_Horror_Green.ToInt() >> 16) & 0xFF));
        es.SetGlyphOffset(0, 0);
        es.DrawGlyph();
        es.Merge();
        es.SetGlyphHSpace(1, 0);
        Sexy::PrimeText::Instance()->Font_AddUserEffect(FONT_EFFECT_HORROR, es.mInstructionList, es.mInstructionListSize);
    }
    {
        EA::Text::EffectsState es;
        int size = PrimeText_Game::ScaleFont(14);
        es.SetGlyphColor(0xFFFFFFFF);
        es.SetGlyphBrush(0, size + 1, 0.9f, 1.0f);
        es.DrawGlyphSmearOutline();
        es.Merge();
        es.Clear();
        es.SetGlyphColor(((PrimeText_Game::Color_Horror_Green.ToInt() << 16) & 0xFF0000) | (PrimeText_Game::Color_Horror_Green.ToInt() & 0xFF00FF00) | ((PrimeText_Game::Color_Horror_Green.ToInt() >> 16) & 0xFF));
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
        es.SetGlyphColor(0xFFFF0000);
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
        es.SetGlyphColor(0xFF00718C);
        es.SetGlyphOffset(0, 0);
        es.DrawGlyph();
        es.Merge();
        es.SetGlyphHSpace(1, 0);
        Sexy::PrimeText::Instance()->Font_AddUserEffect(FONT_EFFECT_OUTLINE_NAVY_SHADOW, es.mInstructionList, es.mInstructionListSize);
    }
}
