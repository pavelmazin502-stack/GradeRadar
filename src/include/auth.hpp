#ifndef AUTH_HPP
#define AUTH_HPP

#include <string>

void prepareAccountFile(const std::string& filePath, const std::string& password);

bool verifyPassword(const std::string& filePath, const std::string& password);

#endif