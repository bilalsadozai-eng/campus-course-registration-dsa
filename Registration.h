#ifndef REGISTRATION_H
#define REGISTRATION_H

#include <cstddef>
#include <cstdint>
#include <string>

// Packs (studentID, courseID) into one 64-bit key:
// studentID occupies the high 32 bits, courseID the low 32 bits.
// The mapping is bijective for 32-bit IDs, so distinct pairs never produce the same key.
inline uint64_t makeKey(uint32_t studentID, uint32_t courseID) {
    return (static_cast<uint64_t>(studentID) << 32) | static_cast<uint64_t>(courseID);
}

inline uint32_t keyStudentID(uint64_t key) {
    return static_cast<uint32_t>(key >> 32);
}

inline uint32_t keyCourseID(uint64_t key) {
    return static_cast<uint32_t>(key & 0xFFFFFFFFULL);
}

// Common interface implemented by every candidate data structure.
class IRegistrationSystem {
public:
    virtual ~IRegistrationSystem() = default;

    virtual bool enroll(uint64_t key) = 0;             // false if already enrolled
    virtual bool drop(uint64_t key) = 0;               // false if not found
    virtual bool isEnrolled(uint64_t key) const = 0;   // membership lookup
    virtual size_t size() const = 0;                   // number of stored registrations
    virtual size_t estimatedMemoryBytes() const = 0;   // analytical memory estimate
    virtual void clear() = 0;                          // remove all registrations
    virtual std::string name() const = 0;              // structure label for reports
    virtual size_t operationCount() const = 0;         // key comparisons / probes since last reset
    virtual void resetOperationCount() = 0;
};

#endif // REGISTRATION_H
