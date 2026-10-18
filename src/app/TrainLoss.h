#pragma once

#include "i18n/catalog/Log.h"

#include <cmath>
#include <map>
#include <stdexcept>
#include <string>

namespace spirula {

inline void check_training_losses(int step, const std::map<std::string, float>& losses) {
    for (const auto& [name, value] : losses) {
        if (name == "cur_num_splats" || name == "max_num_splats" ||
            name == "num_added" || name == "num_dead" || name == "num_relocated")
            continue;
        // A perfect image match has zero MSE and positive infinite PSNR.
        if (name == "psnr" && std::isinf(value) && value > 0.0f) continue;
        if (std::isfinite(value)) continue;
        throw std::runtime_error(i18n::format(i18n::msg::log::warn_diverged_loss,
                                            {(long long)step, name, (double)value}));
    }
}

}  // namespace spirula
