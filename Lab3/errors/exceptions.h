#ifndef PROGRAMENGENIRING_EXCEPTIONS_H
#define PROGRAMENGENIRING_EXCEPTIONS_H

#include <exception>
#include <string>

class LabException : public std::exception {
private:
    std::string message_;

public:
    LabException(const std::string& message)
        : message_(message) {}

    const char* what() const noexcept override {
        return message_.c_str();
    }
};

class IndexOutOfRangeException final : public LabException {
public:
    IndexOutOfRangeException(const std::string& message)
        : LabException(message) {}
};

class InvalidArgumentException final : public LabException {
public:
    InvalidArgumentException(const std::string& message)
        : LabException(message) {}
};

class EmptyContainerException final : public LabException {
public:
    EmptyContainerException(const std::string& message)
        : LabException(message) {}
};

class NullPointerException final : public LabException {
public:
    NullPointerException(const std::string& message)
        : LabException(message) {}
};

class SizeMismatchException final : public LabException {
public:
    SizeMismatchException(const std::string& message)
        : LabException(message) {}
};

class OverflowException final : public LabException {
public:
    OverflowException(const std::string& message)
        : LabException(message) {}
};

class NotImplementedException final : public LabException {
public:
    NotImplementedException(const std::string& message)
        : LabException(message) {}
};

#endif
