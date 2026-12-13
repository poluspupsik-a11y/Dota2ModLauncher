#pragma once

#include <string>
#include <vector>

// Looks up a preview embedded in the exe by the mod file name (without .vpk).
bool GetEmbeddedPreview(const std::string& name, std::vector<unsigned char>& out);

// Looks up a store preview embedded in the exe by its file name (with .jpg).
bool GetEmbeddedStorePreview(const std::string& name, std::vector<unsigned char>& out);
