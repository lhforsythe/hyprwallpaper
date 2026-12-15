#include <iostream>
#include <gtkmm.h>
#include <filesystem>
#include <format>
#include <fstream>
#include <string>
#include <thread>
using namespace std;

void createDirectory(string);
string getCurrentWallpaper();
void getWallpapers(string&, Gtk::FlowBox*&);
void reloadWallpapers(string, Gtk::FlowBox*);
void getDirectories(string&, Glib::RefPtr<Gtk::StringList>&);
void changeDefDir(string, string, string);
bool getPersistence(Gtk::CheckButton*);
void reloadWEWallpapers(vector<string>, Gtk::FlowBox*);
vector<string> getWEDirectories();
vector<string> getDisplays();

//globals
string static const homeDir = getenv("HOME");
string static const WE = homeDir + "/.steam/steam/steamapps/workshop/content/431960/";
string static defWallDirectory = homeDir + "/Pictures/Wallpapers"; //default wallpaper directory, fed into config if not generated
string static const configFile = defWallDirectory + "/wallconfig.txt";
string static color;
bool static isWE = false; //flag for wallpaper engine (if the wallpapers are loaded, ig)
bool static weActive = false; //flag for wallpaper engine (if a wallpaper is actively loaded, I guess this needs to persist?)
vector<string> static const displays = getDisplays();


int main(int argc, char *argv[]) {
    //initializations
    auto app = Gtk::Application::create("org.lforsythe.hyprwallpaper", Gio::Application::Flags::NON_UNIQUE);
    auto css = Gtk::CssProvider::create();
    auto builder = Gtk::Builder::create_from_file(ROOT"/hyprwallpaper.ui");
    auto grid = builder->get_widget<Gtk::FlowBox>("DaGrid");
    auto selectedWallpaper = builder->get_widget<Gtk::Picture>("selectedWP");
    auto setWallpaperBtn = builder->get_widget<Gtk::Button>("setWallpaperBtn");
    auto container = builder->get_widget<Gtk::Box>("container");
    auto settingsBtn = builder->get_widget<Gtk::MenuButton>("settingsBtn");
    auto persistOpt = builder->get_widget<Gtk::CheckButton>("persist");
    bool persistent = getPersistence(persistOpt);
    //auto settingsDialog = builder->get_widget<Gtk::Popover>("settingsDialog");
    auto dropDown = builder->get_widget<Gtk::DropDown>("zeDropDown");
    auto sourceDropDown = builder->get_widget<Gtk::DropDown>("sourceDropDown");
     auto configEntry = builder->get_widget<Gtk::Entry>("configEntry");
    auto pWindow = builder->get_widget<Gtk::Window>("DaWindow");
    auto colorBtn = builder->get_widget<Gtk::ColorDialogButton>("color-btn");
    auto colorDialog = builder->get_widget<Gtk::ColorDialog>("color-dialog");
    css->load_from_path(ROOT"/style.css");
    Gtk::StyleProvider::add_provider_for_display(pWindow->get_display(), css,
  GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    Glib::RefPtr<Gio::ListModel> PtrList = dropDown->get_model(); //get the model from the dropdown, which is the StringList
    Glib::RefPtr<Gtk::StringList> directoryList = dynamic_pointer_cast<Gtk::StringList>(PtrList); //cast from a pointer (what get_model() poops out) to a regular old StringList object (so append method works)09o

    //css stoof
    //change background color
    //css->load_from_data(format(":root {{ --color: {}; }}", colorDialog->get_));
    container->add_css_class("background");
    setWallpaperBtn->add_css_class("btn");
    settingsBtn->add_css_class("btn");

    //fetch wallpapers and directories and other stuff >_<
    string wallDirectory = defWallDirectory;
    if (!filesystem::exists(configFile)) {
        system(("touch " + configFile).c_str());
        ofstream configFS(configFile);
        configFS << defWallDirectory;
        configFS.close();
    }
    ifstream configIS(configFile);
    getline(configIS, wallDirectory);
    configEntry->set_placeholder_text(wallDirectory);

    string curWallDirectory = defWallDirectory; //set active directory to just home.
    createDirectory(wallDirectory);
    selectedWallpaper->set_filename(getCurrentWallpaper());
    selectedWallpaper->add_css_class("current_wallpaper");
    selectedWallpaper->set_size_request(400,320);
    selectedWallpaper->set_content_fit(Gtk::ContentFit::COVER);
    getWallpapers(defWallDirectory, grid); //get local wallpapers in cur directory
    vector<string> WEWallpapers = getWEDirectories(); //get all wallpaper engine wallpapers
    getDirectories(defWallDirectory, directoryList); //get local wallpaper directories

    //interactive stoof
    grid->signal_child_activated().connect([selectedWallpaper](Gtk::FlowBoxChild* child) {
        auto wallpaperSelection = dynamic_cast<Gtk::Picture*>(child->get_child());
        if (wallpaperSelection) {
            auto selWallFile = wallpaperSelection->get_file();
            auto selWallName = wallpaperSelection->get_name();
            string selWallPath = selWallFile->get_path().c_str();
            cout << "wallpaper " << selWallPath << " selected" << endl;
            selectedWallpaper->set_filename(selWallPath);
            selectedWallpaper->set_name(selWallName);
        }
    });
    setWallpaperBtn->signal_clicked().connect([selectedWallpaper, persistent]() {
        auto selWallFile = selectedWallpaper->get_file();
        string selWallPath = selWallFile->get_path().c_str();
        if (!isWE) { // 'tis a local file
            if (weActive) { // if wallpaper engine is active, kill it so a local wallpaper can take precedence.
                system("pkill -9 -f linux-wallpaper");
            }
            system(("hyprctl hyprpaper wallpaper ,\"" + selWallPath + "\"").c_str());
            if (persistent) {
                ofstream hyprpaperConfig(homeDir + "/.config/hypr/hyprpaper.conf", ios::out);
                if (hyprpaperConfig.is_open()) {
                    hyprpaperConfig << "wallpaper {" << endl
                        << "monitor = " << endl
                        << "path = " + selWallPath << endl
                        << "fit_mode = cover" << endl
                        << "}";
                } else {
                    cout << "couldn't save hyprpaper config, so changes won't persist :[";
                }
                hyprpaperConfig.close();
            }
            cout << "wp set to (local): " << selWallPath << endl;
        } else { // 'tis a wallpaper engine wallpaper
            //vector<string> displays = getDisplays();
            system("pkill -9 -f linux-wallpaper"); //kill any previous instance of wallpaper engine, 'cause I don't want a bunch of children processes running
            auto selWallID = selectedWallpaper->get_name();
            for (int i = 0; i < displays.size(); i++) { //apply to each display
                string cmd = "linux-wallpaperengine --scaling fill --screen-root " + displays[i] + " --bg " + selWallID + "&";
                cout << cmd << endl;
                system((cmd).c_str());
            }
            weActive = true;
            cout << "wp set to (wp engine): " << selWallID << endl;
        }});

    persistOpt->signal_toggled().connect([persistOpt, &persistent]() {
        ofstream config(configFile, ios::out);
        if (persistOpt->get_active()) {
           persistent = true;
            if (config.is_open()) {
                config << persistent;
            }
       } else {
           persistent = false;
           if (config.is_open()) {
                config << persistent;
            }
       }
    });
    //settingsBtn->signal_clicked().connect([settingsDialog]() {
    //    settingsDialog->show();
    //});
    sourceDropDown->property_selected().signal_changed().connect([sourceDropDown, WEWallpapers, &grid, &curWallDirectory] () {
        int selected = sourceDropDown->get_selected();
        if (selected == 1) {
            isWE = true;
            thread([WEWallpapers, grid] {
                reloadWEWallpapers(WEWallpapers, grid);
            }).detach();
        } else {
            isWE = false;
            thread([curWallDirectory, grid] {
                reloadWallpapers(curWallDirectory, grid);
            }).detach();
        }
    });
    dropDown->property_selected().signal_changed().connect([dropDown, wallDirectory, directoryList, &curWallDirectory, &grid]() {
        auto childIndex = dropDown->get_selected();
        string chDirName = directoryList->get_string(childIndex);
        cout << chDirName + " Selected" << endl;
        curWallDirectory = defWallDirectory + "/" + chDirName;
        cout << "current wallpaper directory changed! -> " << curWallDirectory << endl;
        // reload grid
        thread([curWallDirectory, grid] {
            reloadWallpapers(curWallDirectory, grid);
        }).detach();
    });

    configEntry->signal_activate().connect([configEntry, wallDirectory, &grid]() {
        string entStr = (configEntry->get_text()).c_str();
        configEntry->set_placeholder_text(entStr);
        changeDefDir(entStr, configFile, wallDirectory);
        reloadWallpapers(entStr, grid);
    });
    app->signal_startup().connect([&]() {
        app->add_window(*pWindow);
        app->hold();
        pWindow->set_visible(true);
    });
    return app->run(argc, argv);
}

void changeDefDir(string entStr, string configFile, string wD) {
     ofstream configFS(configFile);
     configFS << entStr;
     configFS.close();
     // I think this is unnecessary since entStr is already in memory, but I can't figure it out
     ifstream configIS(configFile);
     getline(configIS, wD);
     configIS.close(); // probably could just copy entStr to wD, but Idk
}

bool getPersistence(Gtk::CheckButton* persistOpt) {
    ifstream config(configFile);
    bool persistent = false;
    if (config.is_open()) {
        config >> persistent;
        persistOpt->set_active(persistent);
    }
    config.close();
    return persistent;
}
void createDirectory(string wD) {
    if (!filesystem::exists(wD)) {
        filesystem::create_directory(wD);
    }
    for (const auto & entry : filesystem::directory_iterator(wD))
        cout << entry.path() << endl;

    // create a for iteration that puts each file entry from filesystem::directory_iterator
    // into a string array. Then, create another loop that iterates through the array
    // and creates a new image object for each element in the array (element for each photo in directory)
}

string getCurrentWallpaper() {
    ifstream readIn;
    // credit to paxdiablo on stackexchange for solution
    system("hyprctl hyprpaper listactive > /tmp/current_wallpaper.out"); //read out current wallpaper using hyprpaper, and store this temporarily for read-out.
    readIn.open("/tmp/current_wallpaper.out");
    string currentWallpaper;
    for (int i = 1; i <= 2; i++) { // crudely get the second word in the output, 'cause it outputs display num then current wallpaper
        readIn >> currentWallpaper;
    }
    readIn.close();
    cout << currentWallpaper << endl;
    return currentWallpaper;
}

void getWallpapers(string& wD, Gtk::FlowBox*& grid) {
    vector<string> wallpapers; //vector to store wallpaper objects
    for (const auto & entry : filesystem::directory_iterator(wD)) {
        if (!entry.is_directory()) {
            string path = entry.path();
            wallpapers.push_back(path);
            auto curWallpaper = Gtk::make_managed<Gtk::Picture>();
            curWallpaper->add_css_class("current_wallpaper");

            curWallpaper->set_size_request(260,150);
            curWallpaper->set_content_fit(Gtk::ContentFit::COVER);
            curWallpaper->set_filename(path);
            grid->append(*curWallpaper);
        }
    }
}

vector<string> getWEDirectories() {
    vector<string> wallpapers;
    for (const auto & entry : filesystem::directory_iterator(WE)) {
        if (entry.is_directory()) {
            string wallpaper = entry.path().filename().string();
            wallpapers.push_back(wallpaper);
        }
    }
    return wallpapers;
}
// possibly combine these at a later time to improve disk efficiency (I don't think this contributes much, but an extra read is an extra read).
void getDirectories(string& wD, Glib::RefPtr<Gtk::StringList>& directoryList) {
    vector<string> directories; //store directories in vector
    int workingDirCharCount = wD.length() + 1; //Wallpaper directory char count, plus one to include the extra backslash.
    string directoryNm = "blank";
    for (const auto & entry : filesystem::directory_iterator(wD)) {
        if (entry.is_directory()) {
            string path = entry.path();
            directories.push_back(path);
            directoryNm = path.erase(0, workingDirCharCount);
            directoryList->append(directoryNm);
        }
    }
}

void reloadWallpapers(string wD, Gtk::FlowBox* grid) { // reload wallpapers via grid clear and re-adding pictures within directory to grid
    //pluh
    while (auto child = grid->get_first_child()) {
        grid->remove(*child);
    } cout << "cleared grid!" << endl;

    vector<string> wallpapers; //vector to store wallpaper objects
    for (const auto & entry : filesystem::directory_iterator(wD)) {
        if (!entry.is_directory()) {
            string path = entry.path();
            wallpapers.push_back(path);
            auto curWallpaper = Gtk::make_managed<Gtk::Picture>();
            curWallpaper->add_css_class("current_wallpaper");
            curWallpaper->set_size_request(260,150);
            curWallpaper->set_content_fit(Gtk::ContentFit::COVER);
            curWallpaper->set_filename(path);
            grid->append(*curWallpaper);
            //cout << path << endl;
        }
    }
}

void reloadWEWallpapers(vector<string> wallpapers, Gtk::FlowBox* grid) { // reload wallpapers via grid clear and re-adding pictures within directory to grid
    //pluh
    while (auto child = grid->get_first_child()) {
        grid->remove(*child);
    } cout << "cleared grid!" << endl;

    for (const auto & wp : wallpapers) {
            auto curWallpaper = Gtk::make_managed<Gtk::Picture>();
            string image;
            string gif;
            image = WE + wp + "/preview.jpg";
            if (!filesystem::exists(image)) { //if its not jpg, its prob gif. this is prob inefficient.
                gif = WE + wp + "/preview.gif";
                system(("ffmpeg -i " + gif + " -frames:v 1 " + image).c_str()); // convert gif preview to jpg
                cout << "loaded ze gif" << endl;
            }
            curWallpaper->add_css_class(wp);
            curWallpaper->set_size_request(260,150);
            curWallpaper->set_content_fit(Gtk::ContentFit::COVER);
            curWallpaper->set_name(wp);
            curWallpaper->set_filename(image);
            grid->append(*curWallpaper);
            //cout << path << endl;
    }
}

vector<string> getDisplays() {
    vector<string> displays;
    char line[256];
    FILE *raw = popen("hyprctl -j monitors | jq '.[].name'", "r");
    while (fgets(line, sizeof(line), raw) != NULL) {
        string doot = string(line);
        doot.erase(std::remove(doot.begin(), doot.end(), '\n'), doot.end());
        displays.push_back(doot);
        cout << doot;
    }
    pclose(raw);
    return displays;
}
