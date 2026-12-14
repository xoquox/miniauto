#pragma once
#include <cstdint>
#include <optional>

namespace mini_auto_core {
// Getestete Policy ohne GPIO/WLAN-Seiteneffekte. Hardwareadapter noch offen.
class IgnitionPolicy {
 public:
  enum class State { UNKNOWN, OFF, ON };
  explicit IgnitionPolicy(uint64_t debounce_ms=50, uint64_t afterrun_ms=30000, bool inverted=false)
      : debounce_ms_(debounce_ms), afterrun_ms_(afterrun_ms), inverted_(inverted) {}
  void update(std::optional<bool> raw, uint64_t now, bool manual_setup=false) {
    raw_ = raw;
    if (now < last_now_ || !raw.has_value()) {
      stable_ = State::UNKNOWN;
      candidate_.reset();
      was_on_ = false;
      ap_ = manual_setup;
      last_now_ = now;
      return;
    }
    last_now_ = now;
    bool logical = raw.value() != inverted_;
    if (!candidate_.has_value() || candidate_.value() != logical) {
      candidate_ = logical;
      candidate_since_ = now;
    }
    if (now-candidate_since_ >= debounce_ms_) {
      auto next = logical ? State::ON : State::OFF;
      if (stable_ == State::ON && next == State::OFF) off_since_ = now;
      stable_ = next;
    }
    if (stable_ == State::ON) was_on_ = true;
    ap_ = manual_setup || stable_ == State::ON ||
        (stable_ == State::OFF && was_on_ && now-off_since_ < afterrun_ms_);
  }
  State stable() const { return stable_; }
  std::optional<bool> raw() const { return raw_; }
  bool ap_requested() const { return ap_; }
 private:
  uint64_t debounce_ms_, afterrun_ms_, candidate_since_{0}, off_since_{0}, last_now_{0};
  bool inverted_, was_on_{false}, ap_{false};
  State stable_{State::UNKNOWN};
  std::optional<bool> candidate_, raw_;
};
}
