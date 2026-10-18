#include "app/TrainLoss.h"

#include <cstdio>
#include <limits>

namespace {

int failures = 0;

void check(bool ok, const std::string& label) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", label.c_str());
    if (!ok) ++failures;
}

bool accepts(const std::map<std::string, float>& losses) {
    try {
        spirula::check_training_losses(24716, losses);
        return true;
    } catch (const std::runtime_error& e) {
        check(std::string(e.what()).find("24716") != std::string::npos,
              "failure identifies the step");
        return false;
    }
}

}  // namespace

int main() {
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();
    check(accepts({}), "empty initial readout");
    check(accepts({{"rgb_loss", 0.0f}, {"ssim", 1.0f}, {"psnr", inf}}),
          "zero error permits positive infinite PSNR");
    check(accepts({{"rgb_loss", 0.04f}, {"ssim", 0.9f}, {"psnr", 25.0f},
                   {"depth_loss", 1e6f}, {"normal_reg", -0.1f}}),
          "finite losses do not depend on scene scale");
    check(accepts({{"rgb_loss", 1e4f}}), "finite RGB heuristic remains warning-only");

    for (const char* name : {"rgb_loss", "ssim", "delta_e", "depth_loss", "normal_loss",
                             "alpha_loss", "normal_reg", "alpha_reg", "rgb_dist_reg",
                             "depth_dist_reg", "normal_dist_reg", "psnr"}) {
        check(!accepts({{name, nan}}), std::string(name) + " rejects NaN");
        check(!accepts({{name, -inf}}), std::string(name) + " rejects negative infinity");
        if (std::string(name) != "psnr")
            check(!accepts({{name, inf}}), std::string(name) + " rejects positive infinity");
    }
    check(!accepts({{"psnr", inf}, {"rgb_loss", nan}}),
          "positive infinite PSNR cannot hide a non-finite loss");
    for (const char* name : {"cur_num_splats", "max_num_splats", "num_added",
                             "num_dead", "num_relocated"})
        check(accepts({{name, inf}, {"rgb_loss", 0.1f}}),
              std::string(name) + " is a counter, not a loss");

    bool reached_after_failure = false;
    try {
        spirula::check_training_losses(24716, {{"rgb_loss", nan}});
        reached_after_failure = true;
    } catch (const std::runtime_error& e) {
        check(std::string(e.what()).find("rgb_loss") != std::string::npos,
              "failure identifies the loss");
    }
    check(!reached_after_failure, "non-finite loss unwinds the caller");
    return failures ? 1 : 0;
}
