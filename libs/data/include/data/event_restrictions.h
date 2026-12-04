// Event restriction values: which cars may enter an event.
//
// The game database's EventRestrictions table holds one hexadecimal Value
// string per (event, bucket). The string is a 40-bit presence mask, least
// significant byte first, followed by one big-endian field per set bit in
// ascending bit order. Each bit has a fixed width; bits whose width the
// spec does not give are rejected rather than guessed.
//
// Spec: SPEC-EVENT-RESTRICTIONS (horizon1-recomp docs/specs/EVENT_RESTRICTIONS.md).
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace shift::data {

// Bit numbers of the mask across ForzaTech 360 titles (FH1, FH2, FM3, FM4).
namespace restriction_bit {
inline constexpr int kClass = 0;           // FM3/FM4: 1 byte (CarClass ID)
inline constexpr int kFlag1 = 1;           // FM3/FM4: 0 bytes
inline constexpr int kNumericLimit5 = 5;   // FM3/FM4: 4 bytes
inline constexpr int kYearMin = 8;
inline constexpr int kYearMax = 9;
inline constexpr int kBodyFamily = 11;
inline constexpr int kFamilySpecial = 13;  // FM3/FM4: 1 byte
inline constexpr int kRegion = 15;
inline constexpr int kCountry = 17;
inline constexpr int kMake = 19;
inline constexpr int kModelFamily = 21;
inline constexpr int kCarModel = 23;       // FM3/FM4: 2 bytes
inline constexpr int kDriveType = 25;
inline constexpr int kEngineConfig = 27;   // FM3/FM4: 1 byte
inline constexpr int kEnginePlacement = 29;// FM3/FM4: 1 byte
inline constexpr int kCylinders = 31;      // FM3/FM4: 1 byte
inline constexpr int kAspirationMin = 32;  // FM3/FM4: 1 byte
inline constexpr int kAspiration = 33;     // FM3/FM4: 1 byte
inline constexpr int kFlag34 = 34;
inline constexpr int kCarType = 36;        // FM3/FM4: 1 byte
inline constexpr int kValueMin = 37;
inline constexpr int kValueMax = 38;
inline constexpr int kRallyUpgraded = 39;  // v4 Horizon Rally flag (0x80 in byte 4, width 0)
}  // namespace restriction_bit

// Parameterized bit-width table per title (ARCH-11).
// width[bit] = -1 means unknown (rejected); 0 = presence flag; 1/2/4 = big-endian bytes.
struct RestrictionRuleTable {
  static constexpr int kMaxBits = 64;
  std::string_view title_id = "fh1";
  size_t mask_bytes = 5;
  std::array<int8_t, kMaxBits> widths{};
};

RestrictionRuleTable restriction_rules_fh1();
RestrictionRuleTable restriction_rules_fh2();
RestrictionRuleTable restriction_rules_fm3();
RestrictionRuleTable restriction_rules_fm4();
RestrictionRuleTable restriction_rules_for_id(std::string_view game_id);

// Drive type IDs (List_DriveType).
inline constexpr uint8_t kDriveFwd = 1;
inline constexpr uint8_t kDriveRwd = 2;
inline constexpr uint8_t kDriveAwd = 3;

// One bucket's restrictions. An absent field sets no limit; a set with no
// fields admits every car. Bounds are inclusive.
struct RestrictionSet {
  std::optional<uint32_t> year_min;      // bit 8, 4 bytes
  std::optional<uint32_t> year_max;      // bit 9, 4 bytes
  std::optional<uint8_t> body_family;    // bit 11, 1 byte (List_FamilyBody.Id)
  std::optional<uint8_t> region;         // bit 15, 1 byte (List_Region.Id)
  std::optional<uint8_t> country;        // bit 17, 1 byte (List_Country.CountryID)
  std::optional<uint16_t> make;          // bit 19, 2 bytes (List_CarMake.ID)
  std::optional<uint16_t> model_family;  // bit 21, 2 bytes (List_FamilyModel.Id)
  std::optional<uint8_t> drive_type;     // bit 25, 1 byte (List_DriveType.ID)
  bool flag34 = false;                   // bit 34, no value; no known effect
  std::optional<uint32_t> value_min;     // bit 37, 4 bytes, credits
  std::optional<uint32_t> value_max;     // bit 38, 4 bytes, credits
  bool rally_upgraded = false;           // bit 39 (0x80 in byte 4), no value; car must have Rally upgrades
  // Additional title-specific decoded fields (sorted by bit index: e.g. FM3 class/car/engine bits).
  std::vector<std::pair<int, uint32_t>> extra_fields;

  bool empty() const;
  bool operator==(const RestrictionSet&) const = default;
};

enum class RestrictionError {
  kNone,
  kOddLength,      // odd number of digits
  kTooShort,       // fewer than 10 digits (the mask alone)
  kNotHex,         // a character that is not a hexadecimal digit
  kUnknownBit,     // a set bit whose width the spec does not give
  kTruncated,      // a field runs past the end of the string
  kTrailingBytes,  // bytes left after the last field
};

const char* to_string(RestrictionError error);

struct RestrictionDecode {
  // On any error this is the empty set ("no restrictions"), never a partly
  // decoded one; the caller logs the error with the event ID.
  RestrictionSet set;
  RestrictionError error = RestrictionError::kNone;
  int bit = -1;  // kUnknownBit: the lowest offending bit; kTruncated: the field's bit

  bool ok() const { return error == RestrictionError::kNone; }
};

// Decodes a Value string using FH1 rules (default) or an explicit title rule table.
RestrictionDecode decode_restriction_value(std::string_view value);
RestrictionDecode decode_restriction_value(std::string_view value, const RestrictionRuleTable& rules);

// Encodes a set back to a Value string: the mask, then each present field,
// in upper-case hex digits.
std::string encode_restriction_value(const RestrictionSet& set);
std::string encode_restriction_value(const RestrictionSet& set, const RestrictionRuleTable& rules);

// The car properties the restrictions test.
struct CarProperties {
  uint32_t year = 0;   // model year
  uint32_t value = 0;  // price in credits
  uint8_t body_family = 0;
  uint8_t region = 0;
  uint8_t country = 0;
  uint16_t make = 0;
  uint16_t model_family = 0;
  uint8_t drive_type = 0;
  bool rally_upgraded = false;
};

// True when the car satisfies every field present in the set.
bool car_passes(const RestrictionSet& set, const CarProperties& car);

// An event keeps four buckets (BucketId 0 to 3). The disc only uses bucket
// 0. How buckets combine is not specified, so this type only stores them;
// callers test one bucket with car_passes.
inline constexpr int kRestrictionBuckets = 4;

struct EventRestrictions {
  std::array<RestrictionSet, kRestrictionBuckets> buckets{};
};

enum class BucketError { kNone, kOutOfRange, kBadValue };

// Decodes `value` into `event.buckets[bucket_id]`. A bucket outside 0..3 is
// refused and leaves the event unchanged; a rejected value stores the empty
// set. `decode` (optional) receives the value's decode result.
BucketError set_restriction_bucket(EventRestrictions& event, int64_t bucket_id,
                                   std::string_view value, RestrictionDecode* decode = nullptr);

}  // namespace shift::data
