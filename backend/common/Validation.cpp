#include "Validation.h"
#include "Json.h"
#include <cctype>
#include <sstream>

using std::string;
using std::vector;

// =============================================================
//  Text helpers
// =============================================================

string lowercase(string text) {
    for (size_t i = 0; i < text.size(); i++) {
        text[i] = (char)std::tolower((unsigned char)text[i]);
    }
    return text;
}

string cleanText(const string& text) {
    std::istringstream words(text);
    string word, out;
    while (words >> word) {
        if (!out.empty()) out += " ";
        out += word;
    }
    return out;
}

static bool contains(const vector<string>& list, const string& text) {
    for (size_t i = 0; i < list.size(); i++) {
        if (list[i] == text) return true;
    }
    return false;
}

// "Bakery, Dairy or Packaged"
static string joinWithOr(const vector<string>& list) {
    string out;
    for (size_t i = 0; i < list.size(); i++) {
        if (i > 0) out += (i + 1 == list.size()) ? " or " : ", ";
        out += list[i];
    }
    return out;
}

// =============================================================
//  Plain input checks
// =============================================================

string checkName(const string& name, const string& what) {
    if (name.empty()) return "Please enter " + what + ".";

    int letters = 0, characters = 0;
    for (size_t i = 0; i < name.size(); i++) {
        unsigned char c = (unsigned char)name[i];
        if ((c & 0xC0) == 0x80) continue;          // later byte of an Urdu (UTF-8) letter
        characters++;
        if (std::isalpha(c) || c >= 0x80) letters++;
        else if (!std::isdigit(c) && string(" &'.,()-/").find((char)c) == string::npos) {
            return string("The character ") + (char)c + " can't be used in " + what + ".";
        }
    }
    if (letters < 3) return "Please use at least 3 letters for " + what + ".";
    if (characters > 40) return "Please keep " + what + " to 40 characters or fewer.";
    return "";
}

string checkServings(int quantity) {
    if (quantity < 1 || quantity > MAX_SERVINGS) {
        return "Servings must be a whole number from 1 to " + num(MAX_SERVINGS) + ".";
    }
    return "";
}

// =============================================================
//  Fixed lists
// =============================================================

const vector<string>& foodCategories() {
    static const vector<string> list = {"Cooked Meals", "Bakery", "Produce", "Dairy", "Packaged"};
    return list;
}

const vector<string>& donorTypes() {
    static const vector<string> list = {"Restaurant", "Bakery", "Grocery Store", "Caterer", "Hotel"};
    return list;
}

bool isCategory(const string& text) { return contains(foodCategories(), text); }
bool isDonorType(const string& text) { return contains(donorTypes(), text); }

bool isOrganizationType(const string& text) {
    static const vector<string> list = {"Shelter", "Orphanage", "Food Bank", "Elderly Care",
                                        "Student Group", "Community Kitchen"};
    return contains(list, text);
}

// =============================================================
//  Rule 1: what each kind of donor really has to give
//  A grocery store has no kitchen, so it can't donate cooked meals.
// =============================================================

static vector<string> categoriesFor(const string& donorType) {
    if (donorType == "Restaurant")    return {"Cooked Meals", "Bakery", "Dairy"};
    if (donorType == "Bakery")        return {"Bakery", "Packaged"};
    if (donorType == "Grocery Store") return {"Bakery", "Produce", "Dairy", "Packaged"};
    if (donorType == "Caterer")       return {"Cooked Meals", "Bakery", "Dairy"};
    if (donorType == "Hotel")         return {"Cooked Meals", "Bakery", "Produce", "Dairy"};
    return vector<string>();
}

bool canDonate(const string& donorType, const string& category) {
    return contains(categoriesFor(donorType), category);
}

string checkDonorFood(const string& donorName, const string& donorType, const string& category) {
    if (canDonate(donorType, category)) return "";
    return donorName + " is a " + lowercase(donorType) + ", so it can't donate " + lowercase(category) +
           ". It can give " + lowercase(joinWithOr(categoriesFor(donorType))) + ".";
}

// =============================================================
//  Rule 2: how long each kind of food stays safe to eat
// =============================================================

int maxShelfLife(const string& category) {
    if (category == "Cooked Meals") return 3;
    if (category == "Bakery") return 7;
    if (category == "Produce") return 14;
    if (category == "Dairy") return 14;
    return 60;   // Packaged
}

// =============================================================
//  Rule 3: the food's name has to fit its category
//  The LAST word we know decides, because that is what the food is:
//  "chicken pulao" is a pulao, "banana bread" is a bread.
// =============================================================

struct FoodWord {
    const char* word;
    const char* category;
};

// A word that fits two categories is listed twice.
static const FoodWord FOOD_WORDS[] = {
    {"pulao", "Cooked Meals"}, {"pilau", "Cooked Meals"}, {"biryani", "Cooked Meals"},
    {"karahi", "Cooked Meals"}, {"qorma", "Cooked Meals"}, {"korma", "Cooked Meals"},
    {"handi", "Cooked Meals"}, {"nihari", "Cooked Meals"}, {"haleem", "Cooked Meals"},
    {"paya", "Cooked Meals"}, {"salan", "Cooked Meals"}, {"curry", "Cooked Meals"},
    {"daal", "Cooked Meals"}, {"chawal", "Cooked Meals"}, {"chana", "Cooked Meals"},
    {"sabzi", "Cooked Meals"}, {"keema", "Cooked Meals"}, {"qeema", "Cooked Meals"},
    {"tikka", "Cooked Meals"}, {"kebab", "Cooked Meals"}, {"kabab", "Cooked Meals"},
    {"paratha", "Cooked Meals"}, {"samosa", "Cooked Meals"}, {"pakora", "Cooked Meals"},
    {"sandwich", "Cooked Meals"}, {"burger", "Cooked Meals"}, {"pizza", "Cooked Meals"},
    {"shawarma", "Cooked Meals"}, {"soup", "Cooked Meals"}, {"roti", "Cooked Meals"},
    {"roti", "Bakery"}, {"naan", "Cooked Meals"}, {"naan", "Bakery"},
    {"pasta", "Cooked Meals"}, {"pasta", "Packaged"},
    {"noodle", "Cooked Meals"}, {"noodle", "Packaged"},

    {"bread", "Bakery"}, {"loaf", "Bakery"}, {"loave", "Bakery"}, {"bun", "Bakery"},
    {"croissant", "Bakery"}, {"cake", "Bakery"}, {"pastry", "Bakery"}, {"pastrie", "Bakery"},
    {"muffin", "Bakery"}, {"donut", "Bakery"}, {"bagel", "Bakery"}, {"jamun", "Bakery"},
    {"mithai", "Bakery"}, {"barfi", "Bakery"}, {"ladoo", "Bakery"}, {"jalebi", "Bakery"},
    {"rusk", "Bakery"}, {"rusk", "Packaged"}, {"cookie", "Bakery"}, {"cookie", "Packaged"},
    {"biscuit", "Bakery"}, {"biscuit", "Packaged"},

    {"banana", "Produce"}, {"apple", "Produce"}, {"mango", "Produce"}, {"mangoe", "Produce"},
    {"orange", "Produce"}, {"kinnow", "Produce"}, {"guava", "Produce"}, {"grape", "Produce"},
    {"melon", "Produce"}, {"watermelon", "Produce"}, {"fruit", "Produce"}, {"vegetable", "Produce"},
    {"potato", "Produce"}, {"potatoe", "Produce"}, {"tomato", "Produce"}, {"tomatoe", "Produce"},
    {"onion", "Produce"}, {"carrot", "Produce"}, {"cucumber", "Produce"}, {"cabbage", "Produce"},
    {"cauliflower", "Produce"}, {"spinach", "Produce"}, {"palak", "Produce"}, {"okra", "Produce"},
    {"salad", "Produce"}, {"salad", "Cooked Meals"},

    {"milk", "Dairy"}, {"yogurt", "Dairy"}, {"yoghurt", "Dairy"}, {"dahi", "Dairy"},
    {"cheese", "Dairy"}, {"paneer", "Dairy"}, {"butter", "Dairy"}, {"cream", "Dairy"},
    {"lassi", "Dairy"}, {"raita", "Dairy"},

    {"flour", "Packaged"}, {"atta", "Packaged"}, {"lentil", "Packaged"}, {"sugar", "Packaged"},
    {"salt", "Packaged"}, {"oil", "Packaged"}, {"ghee", "Packaged"}, {"cereal", "Packaged"},
    {"chip", "Packaged"}, {"crisp", "Packaged"}, {"juice", "Packaged"}, {"jam", "Packaged"},
    {"ketchup", "Packaged"}, {"nimko", "Packaged"}
};
static const int FOOD_WORD_COUNT = sizeof(FOOD_WORDS) / sizeof(FOOD_WORDS[0]);

// The categories a single word belongs to (empty if we don't know the word).
// Plurals count too: "bananas" -> banana, "sandwiches" -> sandwich.
static vector<string> categoriesOfWord(const string& word) {
    vector<string> found;
    for (int i = 0; i < FOOD_WORD_COUNT; i++) {
        string known = FOOD_WORDS[i].word;
        if (word == known || word == known + "s" || word == known + "es") {
            found.push_back(FOOD_WORDS[i].category);
        }
    }
    return found;
}

// Lowercase letters only, so "Daal-chawal" becomes two words
static string wordsOnly(const string& food) {
    string text = lowercase(food);
    for (size_t i = 0; i < text.size(); i++) {
        if (!std::isalpha((unsigned char)text[i])) text[i] = ' ';
    }
    return text;
}

string checkSafeToEat(const string& food) {
    static const vector<string> unsafe = {"rotten", "expired", "spoiled", "spoilt", "stale", "moldy", "mouldy"};
    std::istringstream words(wordsOnly(food));
    string word;
    while (words >> word) {
        if (contains(unsafe, word)) return "Food that is " + word + " isn't safe to eat, so it can't be donated.";
    }
    return "";
}

string checkFoodCategory(const string& food, const string& category, const string& donorType) {
    std::istringstream words(wordsOnly(food));
    string word;
    vector<string> fits;
    while (words >> word) {
        // "biryani with raita" is still a biryani
        if (!fits.empty() && (word == "with" || word == "and" || word == "in")) break;
        vector<string> known = categoriesOfWord(word);
        if (!known.empty()) fits = known;
    }

    if (fits.empty() || contains(fits, category)) return "";   // unknown food: trust the user

    bool donorCanGive = false;
    for (size_t i = 0; i < fits.size(); i++) {
        if (canDonate(donorType, fits[i])) donorCanGive = true;
    }
    if (!donorCanGive) {
        return "A " + lowercase(donorType) + " can't donate " + food + ", because it counts as " +
               lowercase(joinWithOr(fits)) + ".";
    }
    return food + " belongs under " + joinWithOr(fits) + ", not " + category + ".";
}
