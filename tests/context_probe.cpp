#include "tinygui.h"

tinygui::Context* contextFromAnotherTranslationUnit() {
    return &tinygui::ctx;
}
