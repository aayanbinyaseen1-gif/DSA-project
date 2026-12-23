#ifndef VALIDATION_H
#define VALIDATION_H

#include <string>
#include <vector>

// =============================================================
//  Checks on everything the user types in, so that only sensible
//  data reaches the heap, queue, hash tables and graph.
//
//  Each check... function returns "" when the value is fine,
//  otherwise a message that explains what is wrong.
// =============================================================

const int MAX_SERVINGS = 5000;        // in one donation or request
const int MAX_PEOPLE_SERVED = 10000;  // by one organisation
const int MEALS_PER_PERSON = 3;       // most servings per person in one request

// ---- text helpers ----
std::string lowercase(std::string text);
std::string cleanText(const std::string& text);   // trims, and collapses double spaces

// ---- plain input checks ----
std::string checkName(const std::string& name, const std::string& what);
std::string checkServings(int quantity);

// ---- fixed lists ----
const std::vector<std::string>& foodCategories();
const std::vector<std::string>& donorTypes();
bool isCategory(const std::string& text);
bool isDonorType(const std::string& text);
bool isOrganizationType(const std::string& text);

// "" if the name is fine, or why food called this ("rotten apples") can't be donated
std::string checkSafeToEat(const std::string& food);

// ---- real-world food rules ----
bool canDonate(const std::string& donorType, const std::string& category);
int maxShelfLife(const std::string& category);     // days
std::string checkDonorFood(const std::string& donorName, const std::string& donorType,
                           const std::string& category);
std::string checkFoodCategory(const std::string& food, const std::string& category,
                              const std::string& donorType);

#endif
