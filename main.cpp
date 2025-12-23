#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <cctype>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <memory>
#include <stdexcept>

using namespace std;

// ==================== Exception Classes ====================
class FileNotFoundException : public exception {
private:
    string filename;
public:
    FileNotFoundException(const string& file) : filename(file) {}
    const char* what() const noexcept override {
        return ("File not found: " + filename).c_str();
    }
};

class MoodNotFoundException : public exception {
private:
    string mood;
public:
    MoodNotFoundException(const string& m) : mood(m) {}
    const char* what() const noexcept override {
        return ("Mood not found in database: " + mood).c_str();
    }
};

class InvalidInputException : public exception {
public:
    const char* what() const noexcept override {
        return "Invalid input provided!";
    }
};

// ==================== Base Class ====================
class QuranicEntity {
protected:
    int id;
    string text;
public:
    QuranicEntity(int id, const string& text) : id(id), text(text) {}
    virtual ~QuranicEntity() {}
    
    virtual void display() const = 0;
    virtual string getDetails() const = 0;
    
    string getText() const { return text; }
    int getId() const { return id; }
};

// ==================== Ayat Class ====================
class Ayat : public QuranicEntity {
private:
    int surahNumber;
    int ayatNumber;
    string surahName;
    string translation;
    string language;
    
public:
    Ayat(int id, int surahNum, int ayatNum, const string& surahName, 
         const string& text, const string& translation, const string& lang)
        : QuranicEntity(id, text), surahNumber(surahNum), ayatNumber(ayatNum),
          surahName(surahName), translation(translation), language(lang) {}
    
    void display() const override {
        cout << "\n" << endl;
        cout << "Quranic Ayat" << endl;
        cout << " Surah: " << surahName << " (" << surahNumber << ":" << ayatNumber << ")" << endl;
        cout << " Ayat: " << text << endl;
        cout << " Translation: " << translation << endl;
        cout << " Language: " << language << endl;
    }
    
    string getDetails() const override {
        stringstream ss;
        ss << "Surah " << surahName << " (" << surahNumber << ":" << ayatNumber << ") - " 
           << text.substr(0, 50) << "...";
        return ss.str();
    }
    
    int getSurahNumber() const { return surahNumber; }
    int getAyatNumber() const { return ayatNumber; }
    string getSurahName() const { return surahName; }
    string getTranslation() const { return translation; }
    
    static string toLowerCase(const string& str) {
        string result = str;
        transform(result.begin(), result.end(), result.begin(), ::tolower);
        return result;
    }
};

// ==================== Mood Category Class ====================
class MoodCategory {
private:
    string moodName;
    string description;
    vector<int> ayatIds;
    
public:
    MoodCategory(const string& name, const string& desc) 
        : moodName(name), description(desc) {}
    
    void addAyatId(int id) {
        ayatIds.push_back(id);
    }
    
    string getName() const { return moodName; }
    string getDescription() const { return description; }
    vector<int> getAyatIds() const { return ayatIds; }
    
    void display() const {
        cout << "\n  Mood: " << moodName << endl;
        cout << "  Description: " << description << endl;
        cout << "  Number of related ayat: " << ayatIds.size() << endl;
    }
    
    bool matches(const string& userMood) const {
        string moodLower = Ayat::toLowerCase(moodName);
        string userMoodLower = Ayat::toLowerCase(userMood);
        
        // Check if mood name contains user mood or vice versa
        return (moodLower.find(userMoodLower) != string::npos) ||
               (userMoodLower.find(moodLower) != string::npos);
    }
};

// ==================== User Class ====================
class User {
private:
    string name;
    string currentMood;
    vector<pair<string, time_t>> moodHistory;
    
public:
    User(const string& userName) : name(userName) {}
    
    void setMood(const string& mood) {
        currentMood = mood;
        moodHistory.push_back({mood, time(nullptr)});
        
        cout << "\nMood recorded: " << mood << endl;
        cout << "  Time: " << getCurrentTime() << endl;
    }
    
    string getMood() const { return currentMood; }
    string getName() const { return name; }
    
    void displayHistory() const {
        if (moodHistory.empty()) {
            cout << "\nNo mood history available." << endl;
            return;
        }
        
        cout << "\n" << endl;
        cout << "                   Mood History                        " << endl;
        
        for (size_t i = 0; i < moodHistory.size(); i++) {
            cout << " " << i + 1 << ". " << moodHistory[i].first;
            cout << " - " << ctime(&moodHistory[i].second);
        }
    }
    
private:
    string getCurrentTime() const {
        time_t now = time(nullptr);
        tm* localTime = localtime(&now);
        stringstream ss;
        ss << put_time(localTime, "%Y-%m-%d %H:%M:%S");
        return ss.str();
    }
};

// ==================== Database Manager Class ====================
class DatabaseManager {
private:
    map<int, shared_ptr<Ayat>> ayatDatabase;
    map<string, shared_ptr<MoodCategory>> moodDatabase;
    
public:
    void loadAyatDatabase(const string& filename) {
        ifstream file(filename);
        if (!file.is_open()) {
            throw FileNotFoundException(filename);
        }
        
        cout << "Loading ayat database..." << endl;
        string line;
        int count = 0;
        
        while (getline(file, line)) {
            try {
                // Format: id|surah_num|ayat_num|surah_name|text|translation|language
                stringstream ss(line);
                string token;
                vector<string> tokens;
                
                while (getline(ss, token, '|')) {
                    tokens.push_back(token);
                }
                
                if (tokens.size() >= 7) {
                    int id = stoi(tokens[0]);
                    int surahNum = stoi(tokens[1]);
                    int ayatNum = stoi(tokens[2]);
                    
                    auto ayat = make_shared<Ayat>(id, surahNum, ayatNum, tokens[3], 
                                                 tokens[4], tokens[5], tokens[6]);
                    ayatDatabase[id] = ayat;
                    count++;
                }
            } catch (const exception& e) {
                cerr << "Warning: Error parsing line: " << line << endl;
                cerr << "Error: " << e.what() << endl;
            }
        }
        
        file.close();
        cout << "Loaded " << count << " ayat from database." << endl;
    }
    
    void loadMoodDatabase(const string& filename) {
        ifstream file(filename);
        if (!file.is_open()) {
            throw FileNotFoundException(filename);
        }
        
        cout << "Loading mood database..." << endl;
        string line;
        int count = 0;
        
        while (getline(file, line)) {
            try {
                stringstream ss(line);
                string moodName, description, idList;
                
                getline(ss, moodName, '|');
                getline(ss, description, '|');
                getline(ss, idList);
                
                auto mood = make_shared<MoodCategory>(moodName, description);
                
                // Parse ayat IDs
                stringstream idStream(idList);
                string idToken;
                while (getline(idStream, idToken, ',')) {
                    try {
                        int id = stoi(idToken);
                        mood->addAyatId(id);
                    } catch (...) {
                        // Skip invalid IDs
                    }
                }
                
                moodDatabase[Ayat::toLowerCase(moodName)] = mood;
                count++;
            } catch (const exception& e) {
                cerr << "Warning: Error parsing mood line: " << line << endl;
            }
        }
        
        file.close();
        cout << "Loaded " << count << " mood categories." << endl;
    }
    
    vector<shared_ptr<Ayat>> getAyatForMood(const string& mood) {
        vector<shared_ptr<Ayat>> result;
        string moodLower = Ayat::toLowerCase(mood);
        
        // Find exact match first
        auto it = moodDatabase.find(moodLower);
        if (it != moodDatabase.end()) {
            for (int id : it->second->getAyatIds()) {
                auto ayatIt = ayatDatabase.find(id);
                if (ayatIt != ayatDatabase.end()) {
                    result.push_back(ayatIt->second);
                }
            }
        }
        
        // If no exact match, try partial matches
        if (result.empty()) {
            for (const auto& pair : moodDatabase) {
                if (pair.second->matches(mood)) {
                    for (int id : pair.second->getAyatIds()) {
                        auto ayatIt = ayatDatabase.find(id);
                        if (ayatIt != ayatDatabase.end()) {
                            result.push_back(ayatIt->second);
                        }
                    }
                    // Limit to first matching mood
                    if (!result.empty()) break;
                }
            }
        }
        
        if (result.empty()) {
            throw MoodNotFoundException(mood);
        }
        
        return result;
    }
    
    vector<string> getAvailableMoods() const {
        vector<string> moods;
        for (const auto& pair : moodDatabase) {
            moods.push_back(pair.second->getName());
        }
        return moods;
    }
    
    void displayAvailableMoods() const {
        cout << "\n" << endl;
        cout << "Available Mood Categories" << endl;
        
        int index = 1;
        for (const auto& pair : moodDatabase) {
            cout << " " << index++ << ". ";
            pair.second->display();
        }
    }
};

// ==================== Recommendation System Class ====================
class RecommendationSystem {
private:
    shared_ptr<DatabaseManager> dbManager;
    
public:
    RecommendationSystem() : dbManager(make_shared<DatabaseManager>()) {
        try {
            dbManager->loadAyatDatabase("quran_ayat.txt");
            dbManager->loadMoodDatabase("mood_categories.txt");
        } catch (const FileNotFoundException& e) {
            cerr << "\nDatabase Error: " << e.what() << endl;
            cerr << "Creating sample databases..." << endl;
            createSampleDatabases();
        }
    }
    
    void recommendAyat(const User& user) {
        try {
            string mood = user.getMood();
            cout << "\nSearching for recommendations for mood: " << mood << endl;
            
            vector<shared_ptr<Ayat>> recommendations = dbManager->getAyatForMood(mood);
            
            cout << "\n" << endl;
            cout << "Quranic Ayat Recommendations" << endl;
            cout << " For: " << user.getName() << endl;
            cout << " Mood: " << mood << endl;
            cout << " Found " << recommendations.size() << " relevant ayat(s):" << endl;
            
            for (size_t i = 0; i < recommendations.size(); i++) {
                cout << "\n Recommendation " << i + 1 << " of " << recommendations.size() << ":" << endl;
                recommendations[i]->display();
                
                if (i < recommendations.size() - 1) {
                    cout << "\n Press Enter to continue to next recommendation...";
                    cin.ignore();
                    cin.get();
                }
            }
            
            // Save recommendations to file
            saveRecommendationsToFile(user, recommendations);
            
        } catch (const MoodNotFoundException& e) {
            cerr << "\nRecommendation Error: " << e.what() << endl;
            cout << "\nHere are some general comforting ayat instead:" << endl;
            displayGeneralComfortAyat();
        }
    }
    
    void displayAvailableMoods() {
        dbManager->displayAvailableMoods();
    }
    
private:
    void createSampleDatabases() {
        // Create sample ayat database
        ofstream ayatFile("quran_ayat.txt");
        ayatFile << "1|1|1|Al-Fatiha|بِسْمِ اللَّهِ الرَّحْمَٰنِ الرَّحِيمِ|In the name of Allah, the Entirely Merciful, the Especially Merciful.|Arabic-English\n";
        ayatFile << "2|2|155|Al-Baqarah|وَلَنَبْلُوَنَّكُمْ بِشَيْءٍ مِنَ الْخَوْفِ وَالْجُوعِ وَنَقْصٍ مِنَ الْأَمْوَالِ وَالْأَنْفُسِ وَالثَّمَرَاتِ ۗ وَبَشِّرِ الصَّابِرِينَ|And We will surely test you with something of fear and hunger and a loss of wealth and lives and fruits, but give good tidings to the patient.|Arabic-English\n";
        ayatFile << "3|94|5|Ash-Sharh|فَإِنَّ مَعَ الْعُسْرِ يُسْرًا|For indeed, with hardship [will be] ease.|Arabic-English\n";
        ayatFile << "4|13|28|Ar-Ra'd|الَّذِينَ آمَنُوا وَتَطْمَئِنُّ قُلُوبُهُمْ بِذِكْرِ اللَّهِ ۗ أَلَا بِذِكْرِ اللَّهِ تَطْمَئِنُّ الْقُلُوبُ|Those who have believed and whose hearts are assured by the remembrance of Allah. Unquestionably, by the remembrance of Allah hearts are assured.|Arabic-English\n";
        ayatFile << "5|39|53|Az-Zumar|قُلْ يَا عِبَادِيَ الَّذِينَ أَسْرَفُوا عَلَىٰ أَنْفُسِهِمْ لَا تَقْنَطُوا مِنْ رَحْمَةِ اللَّهِ|Say, \"O My servants who have transgressed against themselves [by sinning], do not despair of the mercy of Allah.|Arabic-English\n";
        ayatFile << "6|20|132|Taha|وَأْمُرْ أَهْلَكَ بِالصَّلَاةِ وَاصْطَبِرْ عَلَيْهَا|And enjoin prayer upon your family [and people] and be steadfast therein.|Arabic-English\n";
        ayatFile.close();
        
        // Create sample mood database
        ofstream moodFile("mood_categories.txt");
        moodFile << "Sad|Feeling down or unhappy|2,5\n";
        moodFile << "Anxious|Feeling worried or nervous|3,4\n";
        moodFile << "Depressed|Feeling extremely sad or hopeless|5,3\n";
        moodFile << "Stressed|Feeling overwhelmed or under pressure|3,4,6\n";
        moodFile << "Happy|Feeling joyful or content|1,4\n";
        moodFile << "Hopeless|Feeling without hope|5,3\n";
        moodFile << "Peaceful|Feeling calm and serene|4,1\n";
        moodFile.close();
        
        cout << "Sample databases created." << endl;
        
        // Reload databases
        dbManager->loadAyatDatabase("quran_ayat.txt");
        dbManager->loadMoodDatabase("mood_categories.txt");
    }
    
    void displayGeneralComfortAyat() {
        vector<string> generalAyat = {
            "\"Allah does not burden a soul beyond that it can bear...\" (Quran 2:286)",
            "\"Verily, with hardship comes ease.\" (Quran 94:5)",
            "\"So remember Me; I will remember you.\" (Quran 2:152)",
            "\"And He found you lost and guided you.\" (Quran 93:7)",
            "\"Indeed, Allah is with the patient.\" (Quran 2:153)"
        };
        
        for (const auto& ayat : generalAyat) {
            cout << " • " << ayat << endl;
        }
    }
    
    void saveRecommendationsToFile(const User& user, const vector<shared_ptr<Ayat>>& recommendations) {
        string filename = "recommendations_" + user.getName() + "_" + to_string(time(nullptr)) + ".txt";
        ofstream file(filename);
        
        if (file.is_open()) {
            file << "Quranic Ayat Recommendations for " << user.getName() << endl;
            file << "Mood: " << user.getMood() << endl;
            file << "Generated on: " << getCurrentTime() << endl;
            file << "==========================================" << endl << endl;
            
            for (size_t i = 0; i < recommendations.size(); i++) {
                file << "Recommendation " << i + 1 << ":" << endl;
                file << "Surah: " << recommendations[i]->getSurahName();
                file << " (" << recommendations[i]->getSurahNumber() << ":" << recommendations[i]->getAyatNumber() << ")" << endl;
                file << "Ayat: " << recommendations[i]->getText() << endl;
                file << "Translation: " << recommendations[i]->getTranslation() << endl;
                file << "------------------------------------------" << endl;
            }
            
            file.close();
            cout << "\nRecommendations saved to file: " << filename << endl;
        }
    }
    
    string getCurrentTime() {
        time_t now = time(nullptr);
        tm* localTime = localtime(&now);
        stringstream ss;
        ss << put_time(localTime, "%Y-%m-%d %H:%M:%S");
        return ss.str();
    }
};

// ==================== Application Class ====================
class QuranicMoodApp {
private:
    shared_ptr<RecommendationSystem> recommender;
    unique_ptr<User> currentUser;
    
public:
    QuranicMoodApp() : recommender(make_shared<RecommendationSystem>()) {}
    
    void run() {
        displayWelcome();
        getUserInfo();
        
        bool running = true;
        while (running) {
            displayMenu();
            int choice = getMenuChoice();
            
            switch (choice) {
                case 1:
                    setUserMood();
                    break;
                case 2:
                    getRecommendations();
                    break;
                case 3:
                    viewMoodHistory();
                    break;
                case 4:
                    viewAvailableMoods();
                    break;
                case 5:
                    running = false;
                    cout << "\nMay Allah bless you with peace and guidance." << endl;
                    break;
                default:
                    cout << "\nInvalid choice. Please try again." << endl;
            }
        }
    }
    
private:
    void displayWelcome() {
        cout << "Welcome to Quranic Mood-Based Recommendation" << endl;
        cout << "Guidance System" << endl;
        cout << "\nFind comfort and guidance through Quranic verses tailored to your mood.\n" << endl;
    }
    
    void getUserInfo() {
        string name;
        cout << "Please enter your name: ";
        getline(cin, name);
        
        if (name.empty()) {
            name = "Guest";
        }
        
        currentUser = make_unique<User>(name);
        cout << "\nWelcome, " << name << "!" << endl;
    }
    
    void displayMenu() {
        cout << "\n" << endl;
        cout << "Main Menu" << endl;
        cout << " 1. Set/Update Your Mood" << endl;
        cout << " 2. Get Quranic Recommendations" << endl;
        cout << " 3. View Mood History" << endl;
        cout << " 4. View Available Mood Categories" << endl;
        cout << " 5. Exit" << endl;
        cout << " Enter your choice (1-5): ";
    }
    
    int getMenuChoice() {
        string input;
        getline(cin, input);
        
        try {
            return stoi(input);
        } catch (...) {
            return -1;
        }
    }
    
    void setUserMood() {
        string mood;
        cout << "\nHow are you feeling today? (e.g., happy, sad, anxious, stressed, peaceful): ";
        getline(cin, mood);
        
        if (mood.empty()) {
            cout << "Mood cannot be empty. Please try again." << endl;
            return;
        }
        
        currentUser->setMood(mood);
    }
    
    void getRecommendations() {
        if (currentUser->getMood().empty()) {
            cout << "\nPlease set your mood first (Option 1)." << endl;
            return;
        }
        
        recommender->recommendAyat(*currentUser);
    }
    
    void viewMoodHistory() {
        currentUser->displayHistory();
    }
    
    void viewAvailableMoods() {
        recommender->displayAvailableMoods();
    }
};

// ==================== Main Function ====================
int main() {
    try {
        QuranicMoodApp app;
        app.run();
    } catch (const exception& e) {
        cerr << "\nUnexpected error: " << e.what() << endl;
        cerr << "The application will now close." << endl;
        return 1;
    }
    
    return 0;
}