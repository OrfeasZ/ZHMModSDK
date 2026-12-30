#pragma once

#include <string>
#include <cctype>

struct EntityNameCompare {
    static std::string StripSuffix(const std::string& p_String) {
        const size_t s_Position = p_String.find(" (");

        return s_Position == std::string::npos ? p_String : p_String.substr(0, s_Position);
    }

    bool operator()(const std::string& p_A, const std::string& p_B) const {
        const std::string s_A = StripSuffix(p_A);
        const std::string s_B = StripSuffix(p_B);

        size_t s_I = 0;
        size_t s_J = 0;

        while (s_I < s_A.size() && s_J < s_B.size()) {
            if (std::isdigit(static_cast<uint8_t>(s_A[s_I])) &&
                std::isdigit(static_cast<uint8_t>(s_B[s_J]))) {

                size_t s_EndA = s_I;
                size_t s_EndB = s_J;

                while (s_EndA < s_A.size() &&
                    std::isdigit(static_cast<uint8_t>(s_A[s_EndA]))) {
                    ++s_EndA;
                }

                while (s_EndB < s_B.size() &&
                    std::isdigit(static_cast<uint8_t>(s_B[s_EndB]))) {
                    ++s_EndB;
                }

                // Ignore leading zeros for numeric comparison.
                while (s_I < s_EndA && s_A[s_I] == '0') {
                    ++s_I;
                }

                while (s_J < s_EndB && s_B[s_J] == '0') {
                    ++s_J;
                }

                const size_t s_LengthA = s_EndA - s_I;
                const size_t s_LengthB = s_EndB - s_J;

                if (s_LengthA != s_LengthB) {
                    return s_LengthA < s_LengthB;
                }

                const int32_t s_Result = s_A.compare(
                    s_I, s_LengthA,
                    s_B, s_J, s_LengthB
                );

                if (s_Result != 0) {
                    return s_Result < 0;
                }

                s_I = s_EndA;
                s_J = s_EndB;
            }
            else {
                const int32_t s_CharA = std::tolower(static_cast<uint8_t>(s_A[s_I]));
                const int32_t s_CharB = std::tolower(static_cast<uint8_t>(s_B[s_J]));

                if (s_CharA != s_CharB) {
                    return s_CharA < s_CharB;
                }

                ++s_I;
                ++s_J;
            }
        }

        if (s_I < s_A.size()) {
            return false;
        }

        if (s_J < s_B.size()) {
            return true;
        }

        return p_A < p_B;
    }
};