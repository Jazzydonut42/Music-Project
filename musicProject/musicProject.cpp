#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include <algorithm>
#include <fstream>

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>

using namespace std;
//NOTE: any time you make a change you need to press [ctrl] + [shift] + [b]  AND press "build" on top of saving it, this updates the executable

//-----Backend Objects-----

class Song//structure of each song
{
public:
    string filepath;
    string title;
    string artist;
    float lengthSeconds = 0.f;

    Song(const string& path)//constructor
        : filepath(path)
    {
        //structure of title = filepath (audio/song-name.mp3)

        //removes "audio/" title
        auto pos = path.find_last_of("/\\");
        title = (pos == string::npos)
        ? filepath
        : filepath.substr(pos + 1);

        //removes ".mp3" from title
        auto dot = title.find_last_of('.');
        if(dot != string::npos)
        {
            title = title.substr(0,dot);
        }

        //sets artist to after the - in filename, sets title to before the dash
        auto dash = title.find('-');
        if(dash != string::npos)
        {
            artist = title.substr(dash+1);
            title = title.substr(0,dash);
        }
    }
};

class Library//library containg every song available
{
private:
    vector<Song> library;//vector holding all available songs called library

public:
    //looks through specified directory and adds all files that meet loadFolder() requirments are added to "library" vector
    Library(const string& folder = "audio")//constructor
    {
        loadFolder(folder);
    }

    void loadFolder(const string& folder)//goes through folder and adds songs that have .mp3 to the library vector
    {
        for(const auto& entry : filesystem::directory_iterator(folder)) 
        {
            if (entry.path().extension() == ".mp3") 
            {
                library.emplace_back(entry.path().string());
            }
        }
    }
    const vector<Song>& getSongs() const//returns library vector for reference in other classes
    {
        return library;
    }

    //removes a given song from both the library vector and the "audio" folder
    void remove(int index)
    {
        if(index >= 0 && index < (int)library.size())
        {
            filesystem::remove(library[index].filepath);
            library.erase(library.begin() + index);
        }
    }
};

class Playlist//user created playlist of added song objects
{
private:
    vector<const Song*> tracks;//vector of pointers referencing library vector
    int currentIndex = 0;
public:
    string playlistTitle;
    //constructor, on playlist def use [Playlist newPlaylist("newPlaylist")]
    Playlist(const string& title = "newPlaylist")
    {
        playlistTitle = title;
    }
    //add a song to tracks
    void add(const Song* song)
    {
        tracks.push_back(song);
    }
    //remove a song from tracks 
    void remove(int index) 
    {
        if(index >= 0 && index < tracks.size()) 
        {
            tracks.erase(tracks.begin() + index);
            if (currentIndex >= tracks.size())
            {
               currentIndex = 0; 
            } 
        }
    }
    //returns current song's index
    const Song* current() const
    {
        if(tracks.empty())
        {
            return nullptr;
        }
        return tracks[currentIndex];
    }
    //returns next song's index
    const Song* next() 
    {
        if (tracks.empty())
        {
            return nullptr;
        } 
        currentIndex = (currentIndex + 1) % tracks.size();
        return tracks[currentIndex];
    }
    //returns previous song's index
    const Song* previous() 
    {
        if (tracks.empty())
        {
            return nullptr;
        }
        currentIndex = (currentIndex - 1 + tracks.size()) % tracks.size();
        return tracks[currentIndex];
    }
    //update indexes
    void reorder(const vector<const Song*>& newOrder)
    {
        const Song* playing = current();
        tracks = newOrder;

        for(int i = 0;i<(int)tracks.size();i++)
        {
            if(tracks[i] == playing)
            {
                currentIndex = i;
                break;
            }
        }
    }
    //returns current index + 1, for corner display
    int getCurrentIndex()
    {
        return currentIndex + 1;
    }
    //returns playlist size
    int getPlaylistSize() const
    {
        return tracks.size();
    }

    //returns songs (tracks) in playlist
    const vector<const Song*>& getTracks() const
    {
        return tracks;
    }

    //sets current index to whatever called this function
    void setCurrentIndex(int index)
    {
        if(index >= 0 && index < (int)tracks.size())
        {
            currentIndex = index;
        }
    }
};

class PlaylistManager//manages user created playlist objects
{
    private:
        vector<Playlist> playlists;
        int currentIndex = 0;

    public:
        //constructor
        PlaylistManager() = default;//default puts default values in all fields if none are specifically defined

        //create a new playlist
        void createPlaylist(const string& title)
        {
            playlists.emplace_back(title);
        }

        //remove a playlist
        void removePlaylist(int index)
        {
            if(index >= 0 && index < playlists.size())
            {
                playlists.erase(playlists.begin() + index);
                if(currentIndex >= playlists.size())
                {
                    currentIndex = 0;
                }  
            }
        }

        //return current playlist's index
        int getCurrentIndex() const
        {
            return currentIndex;
        }

        //updates all pointers, when songs are removed from library it invalidates all pointers and this rebuilds them all
        void reloadFromLibrary(const Library& library)
        {
            for(Playlist& pl : playlists)
            {
                //save filepaths before clearing
                vector<string> filepaths;
                for(const Song* s : pl.getTracks())
                {
                    filepaths.push_back(s->filepath);
                }

                //clear tracks and re-match against new library pointers
                while(pl.getPlaylistSize() > 0)
                {
                    pl.remove(0);
                }

                for(const string& fp : filepaths)
                {
                    for(const Song& s : library.getSongs())
                    {
                        if(s.filepath == fp)
                        {
                            pl.add(&s);
                            break;
                        }
                    }
                }
            }
        }

        //return current playlist from playlists vector
        Playlist& getCurrent()
        {
            return playlists[currentIndex];
        }

        //change current playlist
        void switchTo(int index)
        {
            if(index >= 0 && index < playlists.size())
            {
                currentIndex = index;
            }
        }

        //returns all playlists in playlists vector (for UI)
        const vector<Playlist>& getPlaylists() const
        {
            return playlists;
        }

        void loadPlaylists(const Library& library, const string& folder = "playlists")
        {
            playlists.clear();// remove the default "newPlaylist" created in constructor

            //if there are no playlists txt files create a blank one
            if(!filesystem::exists(folder))
            {
                playlists.emplace_back("newPlaylist");
                return;
            }
            
            bool foundAny = false;//whether or not a txt was found
            for(const auto& entry : filesystem::directory_iterator(folder))
            {
                if(entry.path().extension() == ".txt")
                {
                    foundAny = true;
                    //playlist name = filename without extension
                    string playlistName = entry.path().stem().string();
                    playlists.emplace_back(playlistName);
                    Playlist& pl = playlists.back();

                    //read each line as a filepath, match against library
                    ifstream file(entry.path());
                    string line;
                    while(getline(file, line))
                    {
                        if(line.empty()) continue;

                        //find matching song in library by filepath
                        for(const Song& s : library.getSongs())
                        {
                            if(s.filepath == line)
                            {
                                pl.add(&s);
                                break;
                            }
                        }
                    }
                }
            }

            //fallback: if no playlists found, keep a default one
            if(!foundAny)
            {
                playlists.emplace_back("newPlaylist");
            }
        }

        //save songs in playlistName.txt
        void savePlaylists(const string& folder = "playlists")
        {
            filesystem::create_directories(folder);
            
            //remove residule txt files
            for(const auto& entry : filesystem::directory_iterator(folder))
            {
                //if file is txt than remove from directory
                if(entry.path().extension() == ".txt")
                {
                    filesystem::remove(entry.path());
                }
            }

            //create new txt file for each playlist and populate it with song filepaths
            for(const Playlist& pl : playlists)
            {
                //create file folder path + / + current playlist title + txt
                ofstream file(folder + "/" + pl.playlistTitle + ".txt");

                //fill txt file with song filepaths
                for(const Song* s : pl.getTracks())
                {
                    file << s->filepath << "\n";//upload filepath + newline
                }
            }
        }
};

class MusicManager//manipulates current song, play, pause, etc
{
private:
    sf::Music music;//sf::Music object from SFML
    const Song* currentSong = nullptr;

public:
    //loads and plays a song
    bool playSong(const Song* song)
    {
        if(!song)//if there is no song throw false
        {
            cout << "No song to play";
            return false;
        }
        
        if(!music.openFromFile(song->filepath))//if file cannot be read throw false
        {
            cout << "Failed to load" << song->filepath << endl;
            return false;
        }

        const_cast<Song*>(song)->lengthSeconds = music.getDuration().asSeconds();//adds song length

        currentSong = song;//updates currentSong for future reference
        music.play();//play

        //terminal output (optional)
        cout << "Now Playing " << song->title << endl;

        cout << "Artist: " << song->artist << endl;

        return true;
    }
    //pause song
    void pause() 
    {
        music.pause();
    }

    //resume song
    void resume() 
    {
        music.play();
    }

    //stop song
    void stop() 
    {
        music.stop();
    }

    //check if song is currently playing
    bool isPlaying() const 
    {
        return music.getStatus() == sf::SoundSource::Status::Playing;
    }

    //adjust volume (0–100)
    void setVolume(float v) 
    {
        music.setVolume(v);
    }

    //get the currently loaded song
    const Song* getCurrentSong() const 
    {
        return currentSong;
    }

    //returns whether or not the song has stopped playing
    bool isStopped() const
    {
        return music.getStatus() == sf::SoundSource::Status::Stopped;
    }

    //returns current time in song as an sf::Time object
    sf::Time getOffset() const
    {
        return music.getPlayingOffset();
    }

    void seek(sf::Time position)
    {
        music.setPlayingOffset(position);
    }
};

//-----User Interface Objects-----

//---universal objects---
struct navBar//always shown at bottom of screen for easy navigation
{
    sf::RectangleShape backDrop;
    
    //library button
    sf::RectangleShape libButton;
    sf::RectangleShape top;
    sf::RectangleShape mid;
    sf::RectangleShape bot;

    //playlistManager Button
    sf::RectangleShape plButton;
    sf::RectangleShape front;
    sf::RectangleShape center;
    sf::RectangleShape back;

    //Song Button
    sf::RectangleShape SongButton;
    sf::CircleShape noteCircle;
    sf::RectangleShape noteRectangle;

    navBar()//constructor
    {
        //background box
        backDrop.setSize({560.f,150.f});
        backDrop.setFillColor(sf::Color(20,20,20));
        backDrop.setPosition({20.f, 730.f});
        backDrop.setOutlineColor(sf::Color(60,60,60));
        backDrop.setOutlineThickness(1.f);

        //LibButton
        libButton.setSize({160.f,110.f});
        libButton.setFillColor(sf::Color(30,30,30));
        libButton.setPosition({40.f, 750.f});
        libButton.setOutlineColor(sf::Color(60,60,60));
        libButton.setOutlineThickness(1.f);

        //top
        top.setFillColor(sf::Color(150,150,150));
        top.setSize({60.f,10.f});
        top.setPosition({90.f,780.f});

        //mid
        mid.setFillColor(sf::Color(150,150,150));
        mid.setSize({60.f,10.f});
        mid.setPosition({90.f,800.f});

        //bot
        bot.setFillColor(sf::Color(150,150,150));
        bot.setSize({60.f,10.f});
        bot.setPosition({90.f,820.f});

        //plButton
        plButton.setSize({160.f,110.f});
        plButton.setFillColor(sf::Color(30,30,30));
        plButton.setPosition({220.f, 750.f});
        plButton.setOutlineColor(sf::Color(60,60,60));
        plButton.setOutlineThickness(1.f);

        //front
        front.setFillColor(sf::Color(150,150,150));
        front.setSize({40.f,40.f});
        front.setPosition({320.f,825.f});
        front.setOrigin({20.f,20.f});
        front.setOutlineColor(sf::Color(30,30,30));
        front.setOutlineThickness(3.f);

        //center
        center.setFillColor(sf::Color(150,150,150));
        center.setSize({40.f,40.f});
        center.setPosition({300.f,805.f});
        center.setOrigin({20.f,20.f});
        center.setOutlineColor(sf::Color(30,30,30));
        center.setOutlineThickness(3.f);

        //back
        back.setFillColor(sf::Color(150,150,150));
        back.setSize({40.f,40.f});
        back.setPosition({280.f,785.f});
        back.setOrigin({20.f,20.f});
        back.setOutlineColor(sf::Color(30,30,30));
        back.setOutlineThickness(3.f);

        //SongButton
        SongButton.setSize({160.f,110.f});
        SongButton.setFillColor(sf::Color(30,30,30));
        SongButton.setPosition({400.f, 750.f});
        SongButton.setOutlineColor(sf::Color(60,60,60));
        SongButton.setOutlineThickness(1.f);

        //noteCircle
        noteCircle.setRadius({25.f});
        noteCircle.setOrigin({25.f,25.f});
        noteCircle.setPosition({480.f,825.f});
        noteCircle.setFillColor(sf::Color(150,150,150));

        //noteRectangle
        noteRectangle.setFillColor(sf::Color(150,150,150));
        noteRectangle.setSize({10.f,60.f});
        noteRectangle.setPosition({495.f,765.f});
    }

    int isClicked(sf::Vector2f mousePos)
    {
        if(libButton.getGlobalBounds().contains(mousePos))//library button
        {
            return 1;
        }

        if(plButton.getGlobalBounds().contains(mousePos))//playlist manager button
        {
            return 2;
        }

        if(SongButton.getGlobalBounds().contains(mousePos))//current song button
        {
            return 3;
        }
        return 0; 
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(backDrop);
        
        window.draw(libButton);
        window.draw(top);
        window.draw(mid);
        window.draw(bot);

        window.draw(plButton);
        window.draw(back);
        window.draw(center);
        window.draw(front);

        window.draw(SongButton);
        window.draw(noteCircle);
        window.draw(noteRectangle);
    }
};

//---song screen objects---

//play button
struct playButton
{   
    sf::CircleShape circle;
    sf::ConvexShape tri{3};
    sf::RectangleShape left;
    sf::RectangleShape right;
    bool isPlaying = false;

    playButton()//constructor
    {
        //circle
        float radius = 50.f;
        circle.setRadius(radius);
        circle.setFillColor(sf::Color(30, 30, 30));//gray
        circle.setOutlineColor(sf::Color(60, 60, 60));
        circle.setOutlineThickness(1.f);
        circle.setOrigin({radius, radius});//origin
        circle.setPosition({300.f, 655.f});//({300.f, 775.f});

        //Rectangles
        //left
        left.setSize({15.f,50.f});//width x height
        left.setFillColor(sf::Color(150,150,150));
        left.setOrigin({7.5,25});
        left.setPosition({285.f, 655.f}); 

        //right
        right.setSize({15.f,50.f});//width x height
        right.setFillColor(sf::Color(150,150,150));
        right.setOrigin({7.5,25});
        right.setPosition({315.f, 655.f}); 
        
        //triangle
        tri.setPoint(0, {0.f, 0.f});//top left
        tri.setPoint(1, {50.f, 25.f});//middle right
        tri.setPoint(2, {0.f, 50.f});//bottom left
        tri.setFillColor(sf::Color(150,150,150));
        tri.setOrigin({25,25});
        tri.setPosition({305.f, 655.f}); 
    }

    bool isClicked(sf::Vector2f mousePos)
    {
        return circle.getGlobalBounds().contains(mousePos);
    }
   
    void draw(sf::RenderWindow& window)
    {
        window.draw(circle);
        if(isPlaying)//if playing show pause icon
        {
            window.draw(left);
            window.draw(right);  
        }
        else//if paused show play icon
        {
            window.draw(tri);
        }
    }
};
//right next button
struct nextButton
{
    sf::CircleShape circle;
    sf::ConvexShape tri1{3};
    sf::ConvexShape tri2{3};

    nextButton()
    {
        //circle
        float radius = 40.f;
        circle.setRadius(radius);
        circle.setFillColor(sf::Color(30, 30, 30));//gray
        circle.setOutlineColor(sf::Color(60, 60, 60));
        circle.setOutlineThickness(1.f);
        circle.setOrigin({radius, radius});//origin
        circle.setPosition({450.f,655.f});

        //leftTriangle
        tri1.setPoint(0,{0.f,0.f});
        tri1.setPoint(1,{30.f,15.f});
        tri1.setPoint(2,{0.f,30.f});
        tri1.setFillColor(sf::Color(150,150,150));
        tri1.setOrigin({15,15});
        tri1.setPosition({435.f,655.f});

        //rightTriangle
        tri2.setPoint(0,{0.f,0.f});
        tri2.setPoint(1,{30.f,15.f});
        tri2.setPoint(2,{0.f,30.f});
        tri2.setFillColor(sf::Color(150,150,150));
        tri2.setOrigin({15,15});
        tri2.setPosition({465.f,655.f});
    }

    bool isClicked(sf::Vector2f mousePos)
    {
        return circle.getGlobalBounds().contains(mousePos);
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(circle);
        window.draw(tri1);
        window.draw(tri2);
    }
};
//left previous button
struct previousButton
{
    sf::CircleShape circle;
    sf::ConvexShape tri1{3};
    sf::ConvexShape tri2{3};

    previousButton()
    {
        //circle
        float radius = 40.f;
        circle.setRadius(radius);
        circle.setFillColor(sf::Color(30, 30, 30));//gray
        circle.setOutlineColor(sf::Color(60, 60, 60));
        circle.setOutlineThickness(1.f);
        circle.setOrigin({radius, radius});//origin
        circle.setPosition({150.f, 655.f});

        //rightTriangle
        tri1.setPoint(0,{30.f,0.f});
        tri1.setPoint(1,{0.f,15.f});
        tri1.setPoint(2,{30.f,30.f});
        tri1.setFillColor(sf::Color(150,150,150));
        tri1.setOrigin({15,15});
        tri1.setPosition({165.f,655.f});

        //leftTriangle
        tri2.setPoint(0,{30.f,0.f});
        tri2.setPoint(1,{0.f,15.f});
        tri2.setPoint(2,{30.f,30.f});
        tri2.setFillColor(sf::Color(150,150,150));
        tri2.setOrigin({15,15});
        tri2.setPosition({135.f,655.f});
    }

    bool isClicked(sf::Vector2f mousePos)
    {
        return circle.getGlobalBounds().contains(mousePos);
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(circle);
        window.draw(tri1);
        window.draw(tri2);
    }
};
//current song progress bar
struct progressBar
{
    sf::RectangleShape totalBar;//duration of song bar
    sf::RectangleShape currBar;//current place in song
    sf::CircleShape currPoint;//circle on end of currBar (for added flavor)

    float totalBarWidth = 500.f;
    float barHeight = 6.f;//constant
    float currBarWidth = 0.f;

    progressBar()//using sf::Vector2f because the values ae modified over time
    {
        //totalBar
        totalBar.setSize(sf::Vector2f(totalBarWidth, barHeight));
        totalBar.setFillColor(sf::Color(60, 60, 60));
        totalBar.setOrigin(sf::Vector2f(0.f, barHeight / 2.f));
        totalBar.setPosition(sf::Vector2f(50.f, 575.f));

        //currBar
        currBar.setSize(sf::Vector2f(0.f, barHeight));
        currBar.setFillColor(sf::Color(150,150,150));
        currBar.setOrigin(sf::Vector2f(0.f, barHeight / 2.f));
        currBar.setPosition(sf::Vector2f(50.f, 575.f));

        //currPoint circle
        float radius = 7.f;
        currPoint.setRadius(radius);
        currPoint.setFillColor(sf::Color(150,150,150));
        currPoint.setOrigin({radius, radius});//origin
        currPoint.setPosition({50.f, 575.f});
    }

    //as the song continues currBar's width increases
    void update(sf::Time offset, float duration)
    {
        if(duration > 0)
        {
            float progress = offset.asSeconds() / duration;//progress = currTime/totalTime in song
            currBar.setSize(sf::Vector2f(totalBarWidth * progress, barHeight));
            currPoint.setPosition(sf::Vector2f(50.f + totalBarWidth * progress, 575.f));
        }
    }

    bool isDragging = false;
    bool isClicked(sf::Vector2f mousePos)
    {
        return currPoint.getGlobalBounds().contains(mousePos);
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(totalBar);
        window.draw(currBar);
        window.draw(currPoint);
    }
};
//displays current song / total songs in playlist in top right corner
struct playlistNumSongs
{
    sf::Font font;
    sf::Text text;

    playlistNumSongs() : text(font)
    {
        if(!font.openFromFile("consola.ttf"))
        {
            cout << "Failed to load font" << endl;
        }
        text.setFont(font);
        text.setCharacterSize(20);
        text.setFillColor(sf::Color(100,100,100));
        text.setPosition({550.f,10.f});
    }

    void update(int current, int total)
    {
        string display = to_string(current) + "/" + to_string(total);//to_string converts ints to strings
        text.setString(display);

        //right align
        sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin({bounds.position.x + bounds.size.x, 0.f});
        text.setPosition({580.f, 10.f});
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(text);
    }
};
//playlist title displayed in song UI
struct playlistTitle
{
    sf::Font font;
    sf::Text text;

    playlistTitle() : text(font)
    {
        if(!font.openFromFile("consola.ttf"))
        {
            cout << "Failed to load font" << endl;
        }
        text.setFont(font);
        text.setCharacterSize(30);
        text.setFillColor(sf::Color::White);
        text.setOrigin({300.f,10.f});
        text.setPosition({300.f,10.f});
    }

    void update(const string& title)
    {
        text.setString(title);

        //centers text automatically on update
        sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin({bounds.position.x + bounds.size.x / 2.f, 0.f});
        text.setPosition({300.f, 10.f});
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(text);
    }
};
//Title of current song
struct songTitle
{
    sf::Font font;
    sf::Text text;

    songTitle() : text(font)
    {
        if(!font.openFromFile("consola.ttf"))
        {
            cout << "Failed to load font" << endl;
        }
        text.setFont(font);
        text.setCharacterSize(30);
        text.setFillColor(sf::Color::White);
        text.setPosition({50.f, 450.f});
    }

    void update(const string& title)
    {
        text.setString(title);
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(text);
    }
};
//Artist of current song
struct songArtist
{
    sf::Font font;
    sf::Text text;

    songArtist() : text(font)
    {
        if(!font.openFromFile("consola.ttf"))
        {
            cout << "Failed to load font" << endl;
        }
        text.setFont(font);
        text.setCharacterSize(24);
        text.setFillColor(sf::Color(100,100,100));
        text.setPosition({50.f, 500.f});
    }

    void update(const string& title)
    {
        text.setString(title);
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(text);
    }
};
//back button
struct songBackButton
{
    sf::CircleShape button;
    sf::RectangleShape top;
    sf::RectangleShape bot;

    songBackButton()
    {
        //circle
        float radius = 30.f;
        button.setRadius({radius});
        button.setFillColor(sf::Color(30, 30, 30));
        button.setOutlineColor(sf::Color(60, 60, 60));
        button.setOutlineThickness(1.f);
        button.setPosition({radius + 20.f,radius + 20.f});
        button.setOrigin({radius,radius});

        //top
        top.setFillColor(sf::Color(150,150,150));
        top.setPosition({50.f,41.f});
        top.setOrigin({15.f,3.f});
        top.setSize({30.f,6.f});
        top.setRotation(sf::degrees(-45.f));

        //bot
        bot.setFillColor(sf::Color(150,150,150));
        bot.setPosition({50.f,59.f});
        bot.setOrigin({15.f,3.f});
        bot.setSize({30.f,6.f});
        bot.setRotation(sf::degrees(45.f));
    }

    void update()
    {

    }

    bool isClicked(sf::Vector2f mousePos)
    {
        return button.getGlobalBounds().contains(mousePos);
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(button);
        window.draw(top);
        window.draw(bot);
    }
};

//---playlist screen objects--- 

//title of current playlist
struct plTitle
{
    sf::Font font;
    sf::Text text;

    plTitle() : text(font)
    {
        if(!font.openFromFile("consola.ttf"))
        {
            cout << "Failed to load font" << endl;
        }
        text.setFont(font);
        text.setCharacterSize(30);
        text.setFillColor(sf::Color::White);
        text.setOrigin({300.f,10.f});
        text.setPosition({300.f,10.f});
    }

    void update(const string& title)
    {
        text.setString(title);

        //centers text automatically on update
        sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin({bounds.position.x + bounds.size.x / 2.f, 0.f});
        text.setPosition({300.f, 10.f});
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(text);
    }
};
//back button to all playlistManagerScreen
struct plBackButton
{
    sf::CircleShape button;
    sf::RectangleShape top;
    sf::RectangleShape bot;

    plBackButton()
    {
        //circle
        float radius = 30.f;
        button.setRadius({radius});
        button.setFillColor(sf::Color(30, 30, 30));
        button.setOutlineColor(sf::Color(60, 60, 60));
        button.setOutlineThickness(1.f);
        button.setPosition({radius + 20.f,radius + 20.f});
        button.setOrigin({radius,radius});

        //top
        top.setFillColor(sf::Color(150,150,150));
        top.setPosition({50.f,41.f});
        top.setOrigin({15.f,3.f});
        top.setSize({30.f,6.f});
        top.setRotation(sf::degrees(-45.f));

        //bot
        bot.setFillColor(sf::Color(150,150,150));
        bot.setPosition({50.f,59.f});
        bot.setOrigin({15.f,3.f});
        bot.setSize({30.f,6.f});
        bot.setRotation(sf::degrees(45.f));
    }

    void update()
    {

    }

    bool isClicked(sf::Vector2f mousePos)
    {
        return button.getGlobalBounds().contains(mousePos);
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(button);
        window.draw(top);
        window.draw(bot);
    }   
};
//song list in playlist
struct plSongList
{
struct SongCard//individual song card in song list
    {
        sf::RectangleShape box;
        sf::Text titleText;
        sf::Text artistText;
        sf::CircleShape rmvButton;
        const Song* songRef = nullptr;

        SongCard(sf::Font& font) : titleText(font), artistText(font) {}
    };

    sf::Font font;
    vector<SongCard> cards;//vector of SongCard objects
    vector<int> toBeRemoved;//vector of songs to be removed
    float cardHeight = 60.f;
    float cardSpacing = 8.f;
    float listTop = 260.f;//top of list, was 200
    float listBottom = 720.f;//bottom of list, was 720

    float scrollOffset = 0.f;
    float maxScroll = 0.f;
    bool removeMode = false;

    plSongList()
    {
        if(!font.openFromFile("consola.ttf"))
        {
            cout << "Failed to load font" << endl;
        }
    };

    void load(const vector<const Song*>& songs)
    {
        cards.clear();//clears initial vector objects, (cleans it residule SongCard objects)

        for(const Song* s : songs)
        {
            SongCard card(font);

            card.songRef = s;

            card.box.setSize({560.f, cardHeight});
            card.box.setFillColor(sf::Color(20, 20, 20));
            card.box.setOutlineColor(sf::Color(60, 60, 60));
            card.box.setOutlineThickness(1.f);

            card.titleText = sf::Text(font);
            card.titleText.setFont(font);
            card.titleText.setCharacterSize(18);
            card.titleText.setFillColor(sf::Color::White);
            card.titleText.setString(s->title);

            card.artistText = sf::Text(font);
            card.artistText.setFont(font);
            card.artistText.setCharacterSize(14);
            card.artistText.setFillColor(sf::Color(100, 100, 100));
            card.artistText.setString(s->artist);

            card.rmvButton.setRadius({15.f});
            card.rmvButton.setFillColor(sf::Color(30, 30, 30));
            card.rmvButton.setOutlineColor(sf::Color(60, 60, 60));
            card.rmvButton.setOutlineThickness(1.f);

            cards.push_back(card);
        }

        float totalHeight = cards.size() * (cardHeight + cardSpacing);
        float visibleHeight = listBottom - listTop;
        maxScroll = max(0.f, totalHeight - visibleHeight);
    }
    

    void scroll(float delta)
    {
        scrollOffset += delta * 30.f; //speed
        scrollOffset = max(0.f, min(scrollOffset, maxScroll));
    }

    //WIP for later implimentation, for remving songs and playing them later
    int getClickedIndex(sf::Vector2f mousePos)
    {
        for(int i = 0; i < cards.size(); i++)
        {
            if(cards[i].box.getGlobalBounds().contains(mousePos))
            {
                return i;
            }
        }
        return -1;
    }

    int getRmvClickedIndex(sf::Vector2f mousePos)
    {
        for(int i = 0; i < cards.size(); i++)
        {
            if(cards[i].rmvButton.getGlobalBounds().contains(mousePos))
            {
                return i;
            }
        }
        return -1;
    }

    void draw(sf::RenderWindow& window)
    {
        float clipTop = listTop - 2.f;//shows top box outline
        
        sf::FloatRect viewport
        (
            {0.f, clipTop / 900.f},
            {1.f, (listBottom - clipTop) / 900.f}
        );

        sf::View listView
        (
            {300.f, listTop + (listBottom - listTop) / 2.f + scrollOffset},//center
            {600.f, listBottom - clipTop}//size
        );
        listView.setViewport(viewport);
        window.setView(listView);

        for(int i = 0; i < cards.size(); i++)
        {
            float xPos = 20.f;

            cards[i].box.setPosition({xPos, listTop + i * (cardHeight + cardSpacing)});
            cards[i].titleText.setPosition({xPos + 10.f, listTop + i * (cardHeight + cardSpacing) + 8.f});
            cards[i].artistText.setPosition({xPos + 10.f, listTop + i * (cardHeight + cardSpacing) + 34.f});
            
            window.draw(cards[i].box);
            window.draw(cards[i].titleText);
            window.draw(cards[i].artistText);
            
            //remove mode, if rmvButton is clicked from addRmvButtons 
            if(removeMode == true)
            {
                cards[i].rmvButton.setPosition({xPos + 520.f, listTop + i * (cardHeight + cardSpacing) + 15.f});
                window.draw(cards[i].rmvButton);

                //highlight if this card is selected
                auto it = find(toBeRemoved.begin(), toBeRemoved.end(), i);
                if(it != toBeRemoved.end())
                {
                    cards[i].rmvButton.setFillColor(sf::Color(60, 60, 60));
                } 
                else
                {
                    cards[i].rmvButton.setFillColor(sf::Color(30, 30, 30));
                }
            }
            else
            {
                cards[i].rmvButton.setFillColor(sf::Color(60, 60, 60));  // reset on exit
            }
        }
        //resets to default view
        window.setView(window.getDefaultView());
    }
};
//search bar in playlist
struct plTextbox
{
    sf::Font font;
    sf::Text text;
    sf::Text search;
    sf::RectangleShape box;
    sf::CircleShape x;
    sf::RectangleShape xline1;
    sf::RectangleShape xline2;
    string input = "";
    bool isActive = false;
    bool wasCleared = false;//if x button is clicked set to true, used to reset song list in library

    plTextbox() : text(font), search(font)
    {
        if(!font.openFromFile("consola.ttf"))
        {
            cout << "Failed to load font" << endl;
        }

        //texbox
        box.setSize({400.f, 50.f});
        box.setFillColor(sf::Color(30, 30, 30));
        box.setOutlineThickness(1.f);
        box.setOutlineColor(sf::Color(60, 60, 60));
        box.setPosition({170.f, 187.f});

        //text in texbox
        text.setCharacterSize(16);
        text.setFillColor(sf::Color::White);
        text.setPosition({175.f, 203.f});

        //text in textbox when not typing
        search.setCharacterSize(16);
        search.setFillColor(sf::Color(100,100,100));
        search.setPosition({175.f, 203.f});
        search.setString("Search...");

        //x icon's circle
        x.setRadius({15.f});
        x.setOrigin({15,15});
        x.setPosition({545.f,212.f});
        x.setFillColor(sf::Color(30,30,30));
        x.setOutlineColor(sf::Color(60,60,60));
        x.setOutlineThickness(1.f);

        //left slash
        xline1.setSize({20.f, 3.f});
        xline1.setFillColor(sf::Color(150, 150, 150));
        xline1.setOrigin({10.f, 1.5f});
        xline1.setPosition({545.f, 212.f});
        xline1.setRotation(sf::degrees(45.f));

        //right slash
        xline2.setSize({20.f, 3.f});
        xline2.setFillColor(sf::Color(150, 150, 150));
        xline2.setOrigin({10.f, 1.5f});
        xline2.setPosition({545.f, 212.f});
        xline2.setRotation(sf::degrees(-45.f));
    }

    void handleEvent(const sf::Event& event)
    {
        if(const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
        {
            sf::Vector2f mouse = {(float)click->position.x, (float)click->position.y};
            
            if(x.getGlobalBounds().contains(mouse))//check x circle
            {
                input = "";
                text.setString("");
                isActive = false;
                wasCleared = true;
                return;
            }

            isActive = box.getGlobalBounds().contains(mouse);
            //box.setOutlineColor(isActive ? sf::Color::White : sf::Color(60, 60, 60));//changes color of box
        }
        if(isActive)
        {
            if(const auto* keyPress = event.getIf<sf::Event::KeyPressed>())
            {
                //backspace
                if(keyPress->code == sf::Keyboard::Key::Backspace && !input.empty())
                {
                    input.pop_back();
                    text.setString(input);
                }
            }

            //entering characters
            if(const auto* typed = event.getIf<sf::Event::TextEntered>())
            {
                if(typed->unicode >= 32 && typed->unicode < 128)
                {
                    input += static_cast<char>(typed->unicode);
                    text.setString(input);
                }
            }
        }
    }

    string getString()
    {
        return input;
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(box);
        window.draw(text);
        if(input.empty())//only visible when text is NOT being entered
        {
            window.draw(search);
        }

        if(isActive == true)//only visible when text is being entered
        {
            window.draw(x);
            window.draw(xline1);
            window.draw(xline2);
        }
    }
};
//search and sort bar
struct plSearchSort
{
    sf::RectangleShape backBox;
    sf::CircleShape search;
    sf::CircleShape magnifyTop;
    sf::RectangleShape maginifyHandle;
    sf::CircleShape sort;
    sf::ConvexShape sortTriangle{3};
    sf::RectangleShape sortHandle;
    sf::RectangleShape sortBox;
    bool sortBoxClicked = false;
    plTextbox plSearchBox;//instance of textBox for the Search and Sort field

    plSearchSort()
    {
        float radius = 30.f;
        
        //backBox rectangle
        backBox.setFillColor(sf::Color(20,20,20));
        backBox.setSize({560.f,80.f});
        backBox.setPosition({20.f,172.f});
        backBox.setOutlineColor(sf::Color(60, 60, 60));
        backBox.setOutlineThickness(1.f);

        //search circle
        search.setRadius(radius);
        search.setOrigin({radius,radius});
        search.setFillColor(sf::Color(30, 30, 30));//gray
        search.setOutlineColor(sf::Color(60, 60, 60));
        search.setOutlineThickness(1.f);
        search.setPosition({130.f, 212.f});

        //search maginifyTop
        magnifyTop.setRadius({10.f});
        magnifyTop.setOrigin({10.f,10.f});
        magnifyTop.setFillColor(sf::Color(30, 30, 30));
        magnifyTop.setOutlineColor(sf::Color(150, 150, 150));
        magnifyTop.setOutlineThickness(4.f);
        magnifyTop.setPosition({130.f, 207.f});

        //search maginifyHandle
        maginifyHandle.setFillColor(sf::Color(150,150,150));
        maginifyHandle.setPosition({128.f,220});
        maginifyHandle.setSize({4.f,13.f});

        //sort circle
        sort.setRadius(radius);
        sort.setOrigin({radius,radius});
        sort.setFillColor(sf::Color(30, 30, 30));//gray
        sort.setOutlineColor(sf::Color(60, 60, 60));
        sort.setOutlineThickness(1.f);
        sort.setPosition({60.f, 212.f});

        //sort triangle
        sortTriangle.setPoint(0, {0.f, 0.f});//top-left
        sortTriangle.setPoint(1, {30.f, 0.f});//top-right
        sortTriangle.setPoint(2, {15.f, 30.f});//bottom
        sortTriangle.setOrigin({15.f,15.f});
        sortTriangle.setFillColor(sf::Color(150,150,150));
        sortTriangle.setPosition({60.f,212.f});

        //sort handle
        sortHandle.setFillColor(sf::Color(150,150,150));
        sortHandle.setPosition({58.f,220.f});
        sortHandle.setSize({4.f,13.f});

        //sortBox
        sortBox.setFillColor(sf::Color(30,30,30));
        sortBox.setPosition({20.f,259.f});
        sortBox.setSize({560.f,264.f});
        sortBox.setOutlineColor(sf::Color(60,60,60));
        sortBox.setOutlineThickness(1.f);
    }

    //blocks input outside of sortBox while in "sort mode" (sortBoxClicked = true) WIP
    bool sortMode(const sf:: Event& event)
    {
        if(!sortBoxClicked)
        {
            return false;
        }

        if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
        {
            sf::Vector2f mouse(click->position.x, click->position.y);
            return sortBox.getGlobalBounds().contains(mouse);
        }

        return false;
    }
    
    void handleEvent(const sf::Event& event)
    {
        plSearchBox.handleEvent(event);

        //click
        if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
        {
            sf::Vector2f mouse = {(float)click->position.x, (float)click->position.y};

            if (sort.getGlobalBounds().contains(mouse))
            {
                if(sortBoxClicked == false)
                {
                    sortBoxClicked = true;
                }
                else
                {
                    sortBoxClicked = false;
                }
            }
        }
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(backBox);
        window.draw(search);
        window.draw(magnifyTop);
        window.draw(maginifyHandle);
        window.draw(sort);
        window.draw(sortTriangle);
        window.draw(sortHandle);

        if(sortBoxClicked == true)
        {
           window.draw(sortBox); 
        }
        
        plSearchBox.draw(window);
    }
};
//buttons for adding and removing songs
struct plAddRmvButtons
{
    sf::CircleShape add;
    sf::RectangleShape upPlus;
    sf::RectangleShape sidePlus;
    sf::CircleShape rmv;
    sf::RectangleShape sideMinus;
    sf::RectangleShape lCheck;
    sf::RectangleShape rCheck;
    bool rmvMode = false;

    plAddRmvButtons()
    {
        float radius = 30.f;
        //add button circle
        add.setRadius({radius});
        add.setFillColor(sf::Color(30, 30, 30));
        add.setOutlineColor(sf::Color(60, 60, 60));
        add.setOutlineThickness(1.f);
        add.setPosition({60.f, 130.f});
        add.setOrigin({radius,radius});

        //add button top plus
        upPlus.setFillColor(sf::Color(150,150,150));
        upPlus.setPosition({60.f,130.f});
        upPlus.setSize({10.f,30.f});
        upPlus.setOrigin({5.f,15.f});

        //add button side plus
        sidePlus.setFillColor(sf::Color(150,150,150));
        sidePlus.setPosition({60.f,130.f});
        sidePlus.setSize({30.f,10.f});
        sidePlus.setOrigin({15.f,5.f});

        //remove button circle
        rmv.setRadius({radius});
        rmv.setFillColor(sf::Color(30, 30, 30));
        rmv.setOutlineColor(sf::Color(60, 60, 60));
        rmv.setOutlineThickness(1.f);
        rmv.setPosition({130.f, 130.f});
        rmv.setOrigin({radius,radius});

        //remove button side minus
        sideMinus.setFillColor(sf::Color(150,150,150));
        sideMinus.setPosition({130.f,130.f});
        sideMinus.setSize({30.f,10.f});
        sideMinus.setOrigin({15.f,5.f});

        //remove button check icon
        //lCheck
        lCheck.setSize({25.f,10.f});
        lCheck.setPosition({120.f,135.f});
        lCheck.setOrigin({12.5,5.f});
        lCheck.setRotation(sf::degrees(45.f));
        lCheck.setFillColor(sf::Color(150,150,150));

        //rCheck
        rCheck.setSize({35.f,10.f});
        rCheck.setPosition({130.f,135.f});
        rCheck.setOrigin({12.5,5.f});
        rCheck.setRotation(sf::degrees(-45.f));
        rCheck.setFillColor(sf::Color(150,150,150));
    }

    void handleEvent(const sf::Event& event)
    {

    }

    int isClicked(sf::Vector2f mousePos)
    {
        if(add.getGlobalBounds().contains(mousePos))
        {
            return 1;
        }

        if(rmv.getGlobalBounds().contains(mousePos))
        {
            return 2;
        }

        return 0;
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(add);
        window.draw(upPlus);
        window.draw(sidePlus);
        window.draw(rmv);
        
        //toggle between minus and check
        if(rmvMode == false)
        {
            window.draw(sideMinus);
        }
        else
        {
            window.draw(lCheck);
            window.draw(rCheck); 
        }
    }
};
//play playlist starting at song index 0
struct plPlayButton
{
    sf::CircleShape play;
    sf::ConvexShape tri{3};

    plPlayButton()
    {
        float radius = 30.f;

        //play circle
        play.setRadius({radius});
        play.setFillColor(sf::Color(30, 30, 30));
        play.setOutlineColor(sf::Color(60, 60, 60));
        play.setOutlineThickness(1.f);
        play.setPosition({540.f, 130.f});
        play.setOrigin({radius,radius});

        //play icon
        tri.setPoint(0, {0.f, 0.f});//top left
        tri.setPoint(1, {30.f, 15.f});//middle right
        tri.setPoint(2, {0.f, 30.f});//bottom left
        tri.setFillColor(sf::Color(150,150,150));
        tri.setOrigin({25,25});
        tri.setPosition({555.f, 140.f}); 
    }

    bool isClicked(sf::Vector2f mousePos)
    {
        return play.getGlobalBounds().contains(mousePos);
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(play);
        window.draw(tri);
    }
};

//---addToPlaylist screen objects---

//screen title
struct addtoplTitle
{
    sf::Font font;
    sf::Text text;

    addtoplTitle() : text(font)
    {
        if(!font.openFromFile("consola.ttf"))
        {
            cout << "Failed to load font" << endl;
        }
        text.setFont(font);
        text.setCharacterSize(30);
        text.setFillColor(sf::Color::White);
        text.setOrigin({300.f,10.f});
        text.setPosition({300.f,10.f});
    }

    void update(const string& title)
    {
        text.setString(title);

        //centers text automatically on update
        sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin({bounds.position.x + bounds.size.x / 2.f, 0.f});
        text.setPosition({300.f, 10.f});
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(text);
    }
};
//back to current playlist screen button
struct addtoplBackButton
{
    sf::CircleShape button;
    sf::RectangleShape top;
    sf::RectangleShape bot;

    addtoplBackButton()
    {
        //circle
        float radius = 30.f;
        button.setRadius({radius});
        button.setFillColor(sf::Color(30, 30, 30));
        button.setOutlineColor(sf::Color(60, 60, 60));
        button.setOutlineThickness(1.f);
        button.setPosition({radius + 20.f,radius + 20.f});
        button.setOrigin({radius,radius});

        //top
        top.setFillColor(sf::Color(150,150,150));
        top.setPosition({50.f,41.f});
        top.setOrigin({15.f,3.f});
        top.setSize({30.f,6.f});
        top.setRotation(sf::degrees(-45.f));

        //bot
        bot.setFillColor(sf::Color(150,150,150));
        bot.setPosition({50.f,59.f});
        bot.setOrigin({15.f,3.f});
        bot.setSize({30.f,6.f});
        bot.setRotation(sf::degrees(45.f));
    }

    void update()
    {

    }

    bool isClicked(sf::Vector2f mousePos)
    {
        return button.getGlobalBounds().contains(mousePos);
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(button);
        window.draw(top);
        window.draw(bot);
    } 
};
//song list from library to add to playlist
struct addtoplSongList
{
    struct SongCard//individual song card in song list
    {
        sf::RectangleShape box;
        sf::Text titleText;
        sf::Text artistText;
        sf::CircleShape addButton;
        const Song* songRef = nullptr;

        SongCard(sf::Font& font) : titleText(font), artistText(font) {}
    };

    sf::Font font;
    vector<SongCard> cards;//vector of SongCard objects
    vector<int> toBeAdded;//vector of songs to be removed
    float cardHeight = 60.f;
    float cardSpacing = 8.f;
    float listTop = 260.f;//top of list, was 200
    float listBottom = 720.f;//bottom of list, was 720

    float scrollOffset = 0.f;
    float maxScroll = 0.f;
    bool AddMode = false;

    addtoplSongList()
    {
        if(!font.openFromFile("consola.ttf"))
        {
            cout << "Failed to load font" << endl;
        }
    };

    void load(const vector<Song>& songs)
    {
        cards.clear();//clears initial vector objects, (cleans it residule SongCard objects)

        for(const Song& s : songs)
        {
            SongCard card(font);

            card.songRef = &s;

            card.box.setSize({560.f, cardHeight});
            card.box.setFillColor(sf::Color(20, 20, 20));
            card.box.setOutlineColor(sf::Color(60, 60, 60));
            card.box.setOutlineThickness(1.f);

            card.titleText = sf::Text(font);
            card.titleText.setFont(font);
            card.titleText.setCharacterSize(18);
            card.titleText.setFillColor(sf::Color::White);
            card.titleText.setString(s.title);

            card.artistText = sf::Text(font);
            card.artistText.setFont(font);
            card.artistText.setCharacterSize(14);
            card.artistText.setFillColor(sf::Color(100, 100, 100));
            card.artistText.setString(s.artist);

            card.addButton.setRadius({15.f});
            card.addButton.setFillColor(sf::Color(30, 30, 30));
            card.addButton.setOutlineColor(sf::Color(60, 60, 60));
            card.addButton.setOutlineThickness(1.f);

            cards.push_back(card);
        }

        float totalHeight = cards.size() * (cardHeight + cardSpacing);
        float visibleHeight = listBottom - listTop;
        maxScroll = max(0.f, totalHeight - visibleHeight);
    }

    void scroll(float delta)
    {
        scrollOffset += delta * 30.f; //speed
        scrollOffset = max(0.f, min(scrollOffset, maxScroll));
    }

    //WIP for later implimentation, for remving songs and playing them later
    int getClickedIndex(sf::Vector2f mousePos)
    {
        for(int i = 0; i < cards.size(); i++)
        {
            if(cards[i].box.getGlobalBounds().contains(mousePos))
            {
                return i;
            }
        }
        return -1;
    }

    int getAddClickedIndex(sf::Vector2f mousePos)
    {
        for(int i = 0; i < cards.size(); i++)
        {
            if(cards[i].addButton.getGlobalBounds().contains(mousePos))
            {
                return i;
            }
        }
        return -1;
    }

    void draw(sf::RenderWindow& window)
    {
        float clipTop = listTop - 2.f;//shows top box outline
        
        sf::FloatRect viewport
        (
            {0.f, clipTop / 900.f},
            {1.f, (listBottom - clipTop) / 900.f}
        );

        sf::View listView
        (
            {300.f, listTop + (listBottom - listTop) / 2.f + scrollOffset},//center
            {600.f, listBottom - clipTop}//size
        );
        listView.setViewport(viewport);
        window.setView(listView);

        for(int i = 0; i < cards.size(); i++)
        {
            float xPos = 20.f;

            cards[i].box.setPosition({xPos, listTop + i * (cardHeight + cardSpacing)});
            cards[i].titleText.setPosition({xPos + 10.f, listTop + i * (cardHeight + cardSpacing) + 8.f});
            cards[i].artistText.setPosition({xPos + 10.f, listTop + i * (cardHeight + cardSpacing) + 34.f});
            
            window.draw(cards[i].box);
            window.draw(cards[i].titleText);
            window.draw(cards[i].artistText);
            
            //add mode, if addButton is clicked from addRmvButtons 
            if(AddMode == true)
            {
                cards[i].addButton.setPosition({xPos + 520.f, listTop + i * (cardHeight + cardSpacing) + 15.f});
                window.draw(cards[i].addButton);

                //highlight if this card is selected
                auto it = find(toBeAdded.begin(), toBeAdded.end(), i);
                if(it != toBeAdded.end())
                {
                    cards[i].addButton.setFillColor(sf::Color(60, 60, 60));
                } 
                else
                {
                    cards[i].addButton.setFillColor(sf::Color(30, 30, 30));
                }
            }
            else
            {
                cards[i].addButton.setFillColor(sf::Color(60, 60, 60));  // reset on exit
            }
        }
        //resets to default view
        window.setView(window.getDefaultView());
    }
};
//textbox
struct addtoplTextbox
{
    sf::Font font;
    sf::Text text;
    sf::Text search;
    sf::RectangleShape box;
    sf::CircleShape x;
    sf::RectangleShape xline1;
    sf::RectangleShape xline2;
    string input = "";
    bool isActive = false;
    bool wasCleared = false;//if x button is clicked set to true, used to reset song list in library

    addtoplTextbox() : text(font), search(font)
    {
        if(!font.openFromFile("consola.ttf"))
        {
            cout << "Failed to load font" << endl;
        }

        //texbox
        box.setSize({400.f, 50.f});
        box.setFillColor(sf::Color(30, 30, 30));
        box.setOutlineThickness(1.f);
        box.setOutlineColor(sf::Color(60, 60, 60));
        box.setPosition({170.f, 187.f});

        //text in texbox
        text.setCharacterSize(16);
        text.setFillColor(sf::Color::White);
        text.setPosition({175.f, 203.f});

        //text in textbox when not typing
        search.setCharacterSize(16);
        search.setFillColor(sf::Color(100,100,100));
        search.setPosition({175.f, 203.f});
        search.setString("Search...");

        //x icon's circle
        x.setRadius({15.f});
        x.setOrigin({15,15});
        x.setPosition({545.f,212.f});
        x.setFillColor(sf::Color(30,30,30));
        x.setOutlineColor(sf::Color(60,60,60));
        x.setOutlineThickness(1.f);

        //left slash
        xline1.setSize({20.f, 3.f});
        xline1.setFillColor(sf::Color(150, 150, 150));
        xline1.setOrigin({10.f, 1.5f});
        xline1.setPosition({545.f, 212.f});
        xline1.setRotation(sf::degrees(45.f));

        //right slash
        xline2.setSize({20.f, 3.f});
        xline2.setFillColor(sf::Color(150, 150, 150));
        xline2.setOrigin({10.f, 1.5f});
        xline2.setPosition({545.f, 212.f});
        xline2.setRotation(sf::degrees(-45.f));
    }

    void handleEvent(const sf::Event& event)
    {
        if(const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
        {
            sf::Vector2f mouse = {(float)click->position.x, (float)click->position.y};
            
            if(x.getGlobalBounds().contains(mouse))//check x circle
            {
                input = "";
                text.setString("");
                isActive = false;
                wasCleared = true;
                return;
            }

            isActive = box.getGlobalBounds().contains(mouse);
            //box.setOutlineColor(isActive ? sf::Color::White : sf::Color(60, 60, 60));//changes color of box
        }
        if(isActive)
        {
            if(const auto* keyPress = event.getIf<sf::Event::KeyPressed>())
            {
                //backspace
                if(keyPress->code == sf::Keyboard::Key::Backspace && !input.empty())
                {
                    input.pop_back();
                    text.setString(input);
                }
            }

            //entering characters
            if(const auto* typed = event.getIf<sf::Event::TextEntered>())
            {
                if(typed->unicode >= 32 && typed->unicode < 128)
                {
                    input += static_cast<char>(typed->unicode);
                    text.setString(input);
                }
            }
        }
    }

    string getString()
    {
        return input;
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(box);
        window.draw(text);
        if(input.empty())//only visible when text is NOT being entered
        {
            window.draw(search);
        }

        if(isActive == true)//only visible when text is being entered
        {
            window.draw(x);
            window.draw(xline1);
            window.draw(xline2);
        }
    }
};
//search and sort bar
struct addtoplSearchSort
{
    sf::RectangleShape backBox;
    sf::CircleShape search;
    sf::CircleShape magnifyTop;
    sf::RectangleShape maginifyHandle;
    sf::CircleShape sort;
    sf::ConvexShape sortTriangle{3};
    sf::RectangleShape sortHandle;
    sf::RectangleShape sortBox;
    bool sortBoxClicked = false;
    addtoplTextbox searchBox;//instance of textBox for the Search and Sort field

    addtoplSearchSort()
    {
        float radius = 30.f;
        
        //backBox rectangle
        backBox.setFillColor(sf::Color(20,20,20));
        backBox.setSize({560.f,80.f});
        backBox.setPosition({20.f,172.f});
        backBox.setOutlineColor(sf::Color(60, 60, 60));
        backBox.setOutlineThickness(1.f);

        //search circle
        search.setRadius(radius);
        search.setOrigin({radius,radius});
        search.setFillColor(sf::Color(30, 30, 30));//gray
        search.setOutlineColor(sf::Color(60, 60, 60));
        search.setOutlineThickness(1.f);
        search.setPosition({130.f, 212.f});

        //search maginifyTop
        magnifyTop.setRadius({10.f});
        magnifyTop.setOrigin({10.f,10.f});
        magnifyTop.setFillColor(sf::Color(30, 30, 30));
        magnifyTop.setOutlineColor(sf::Color(150, 150, 150));
        magnifyTop.setOutlineThickness(4.f);
        magnifyTop.setPosition({130.f, 207.f});

        //search maginifyHandle
        maginifyHandle.setFillColor(sf::Color(150,150,150));
        maginifyHandle.setPosition({128.f,220});
        maginifyHandle.setSize({4.f,13.f});

        //sort circle
        sort.setRadius(radius);
        sort.setOrigin({radius,radius});
        sort.setFillColor(sf::Color(30, 30, 30));//gray
        sort.setOutlineColor(sf::Color(60, 60, 60));
        sort.setOutlineThickness(1.f);
        sort.setPosition({60.f, 212.f});

        //sort triangle
        sortTriangle.setPoint(0, {0.f, 0.f});//top-left
        sortTriangle.setPoint(1, {30.f, 0.f});//top-right
        sortTriangle.setPoint(2, {15.f, 30.f});//bottom
        sortTriangle.setOrigin({15.f,15.f});
        sortTriangle.setFillColor(sf::Color(150,150,150));
        sortTriangle.setPosition({60.f,212.f});

        //sort handle
        sortHandle.setFillColor(sf::Color(150,150,150));
        sortHandle.setPosition({58.f,220.f});
        sortHandle.setSize({4.f,13.f});

        //sortBox
        sortBox.setFillColor(sf::Color(30,30,30));
        sortBox.setPosition({20.f,259.f});
        sortBox.setSize({560.f,264.f});
        sortBox.setOutlineColor(sf::Color(60,60,60));
        sortBox.setOutlineThickness(1.f);
    }

    //blocks input outside of sortBox while in "sort mode" (sortBoxClicked = true) WIP
    bool sortMode(const sf:: Event& event)
    {
        if(!sortBoxClicked)
        {
            return false;
        }

        if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
        {
            sf::Vector2f mouse(click->position.x, click->position.y);
            return sortBox.getGlobalBounds().contains(mouse);
        }

        return false;
    }
    
    void handleEvent(const sf::Event& event)
    {
        searchBox.handleEvent(event);

        //click
        if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
        {
            sf::Vector2f mouse = {(float)click->position.x, (float)click->position.y};

            if (sort.getGlobalBounds().contains(mouse))
            {
                if(sortBoxClicked == false)
                {
                    sortBoxClicked = true;
                }
                else
                {
                    sortBoxClicked = false;
                }
            }
        }
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(backBox);
        window.draw(search);
        window.draw(magnifyTop);
        window.draw(maginifyHandle);
        window.draw(sort);
        window.draw(sortTriangle);
        window.draw(sortHandle);

        if(sortBoxClicked == true)
        {
           window.draw(sortBox); 
        }
        
        searchBox.draw(window);
    }
};
//toggle addMode,used to confirm current selection of songs to be added
struct addtoplButton
{
    sf::CircleShape add;
    sf::RectangleShape upPlus;
    sf::RectangleShape sidePlus;
    sf::RectangleShape leftSlash;
    sf::RectangleShape rightSlash;
    bool addMode = false;

    addtoplButton()
    {
        float radius = 30.f;
        //add button circle
        add.setRadius({radius});
        add.setFillColor(sf::Color(30, 30, 30));
        add.setOutlineColor(sf::Color(60, 60, 60));
        add.setOutlineThickness(1.f);
        add.setPosition({60.f, 130.f});
        add.setOrigin({radius,radius});

        //add button top plus
        upPlus.setFillColor(sf::Color(150,150,150));
        upPlus.setPosition({60.f,130.f});
        upPlus.setSize({10.f,30.f});
        upPlus.setOrigin({5.f,15.f});

        //add button side plus
        sidePlus.setFillColor(sf::Color(150,150,150));
        sidePlus.setPosition({60.f,130.f});
        sidePlus.setSize({30.f,10.f});
        sidePlus.setOrigin({15.f,5.f});

        //x icon
        rightSlash.setFillColor(sf::Color(150,150,150));
        rightSlash.setPosition({60.f,130.f});
        rightSlash.setSize({10.f,30.f});
        rightSlash.setOrigin({5.f,15.f});
        rightSlash.setRotation(sf::degrees(45.f));

        leftSlash.setFillColor(sf::Color(150,150,150));
        leftSlash.setPosition({60.f,130.f});
        leftSlash.setSize({30.f,10.f});
        leftSlash.setOrigin({15.f,5.f});
        leftSlash.setRotation(sf::degrees(45.f));
    }

    void handleEvent(const sf::Event& event)
    {

    }

    int isClicked(sf::Vector2f mousePos)
    {
        if(add.getGlobalBounds().contains(mousePos))
        {
            return add.getGlobalBounds().contains(mousePos);
        }
        return 0;
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(add);

        //toggle between minus and check
        if(addMode == false)
        {
            window.draw(upPlus);
            window.draw(sidePlus);
        }
        else//addMode == true
        {
            window.draw(rightSlash);
            window.draw(leftSlash);
        }
    }
};
//confirm button, shows up while in addMode
struct addtoplConfirmButton
{
    sf::CircleShape confirm;
    sf::RectangleShape lCheck;
    sf::RectangleShape rCheck;

    addtoplConfirmButton()
    {
        float radius = 30.f;

        //confirm button circle
        confirm.setRadius({radius});
        confirm.setFillColor(sf::Color(30, 30, 30));
        confirm.setOutlineColor(sf::Color(60, 60, 60));
        confirm.setOutlineThickness(1.f);
        confirm.setPosition({130.f, 130.f});
        confirm.setOrigin({radius,radius});

        //confirm button check icon
        //lCheck
        lCheck.setSize({25.f,10.f});
        lCheck.setPosition({120.f,135.f});
        lCheck.setOrigin({12.5,5.f});
        lCheck.setRotation(sf::degrees(45.f));
        lCheck.setFillColor(sf::Color(150,150,150));

        //rCheck
        rCheck.setSize({35.f,10.f});
        rCheck.setPosition({130.f,135.f});
        rCheck.setOrigin({12.5,5.f});
        rCheck.setRotation(sf::degrees(-45.f));
        rCheck.setFillColor(sf::Color(150,150,150));
    }

    int isClicked(sf::Vector2f mousePos)
    {
        if(confirm.getGlobalBounds().contains(mousePos))
        {
            return confirm.getGlobalBounds().contains(mousePos);
        }
        return 0;
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(confirm);
        window.draw(lCheck);
        window.draw(rCheck);
    }
            
};

//---playlistManager screen objects---

//title displayed on PlaylistManager screen
struct playlistManagerTitle
{
    sf::Font font;
    sf::Text text;

    playlistManagerTitle() : text(font)
    {
        if(!font.openFromFile("consola.ttf"))
        {
            cout << "Failed to load font" << endl;
        }
        text.setFont(font);
        text.setCharacterSize(30);
        text.setFillColor(sf::Color::White);
        text.setOrigin({300.f,10.f});
        text.setPosition({300.f,10.f});
    }

    void update(const string& title)
    {
        text.setString(title);

        //centers text automatically on update
        sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin({bounds.position.x + bounds.size.x / 2.f, 0.f});
        text.setPosition({300.f, 10.f});
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(text);
    }
};
//list of playlists shown
struct playlistManagerList
{
    struct PlaylistCard//individual song card in song list
    {
        sf::RectangleShape box;
        sf::Text titleText;
        sf::Text numSongsText;
        sf::CircleShape rmvButton;
        const Playlist* playlistRef = nullptr;

        PlaylistCard(sf::Font& font) : titleText(font), numSongsText(font) {}
    };

    sf::Font font;
    vector<PlaylistCard> cards;//vector of PlaylistCard objects
    vector<int> toBeRemoved;//vector of playlists to be removed, based on playlist index in playlists vector
    float cardHeight = 60.f;
    float cardSpacing = 8.f;
    float listTop = 260.f;//top of list, was 200
    float listBottom = 720.f;//bottom of list, was 720

    float scrollOffset = 0.f;
    float maxScroll = 0.f;
    bool removeMode = false;

    playlistManagerList()
    {
        if(!font.openFromFile("consola.ttf"))
        {
            cout << "Failed to load font" << endl;
        }
    };

    void load(const vector<Playlist>& playlists)
    {
        cards.clear();//clears initial vector objects, (cleans it residule playlistCard objects)

        for(const Playlist& s : playlists)
        {
            PlaylistCard card(font);

            card.playlistRef = &s;//reference to each playlist as you scroll

            card.box.setSize({560.f, cardHeight});
            card.box.setFillColor(sf::Color(20, 20, 20));
            card.box.setOutlineColor(sf::Color(60, 60, 60));
            card.box.setOutlineThickness(1.f);

            card.titleText = sf::Text(font);
            card.titleText.setFont(font);
            card.titleText.setCharacterSize(18);
            card.titleText.setFillColor(sf::Color::White);
            card.titleText.setString(s.playlistTitle);

            card.numSongsText = sf::Text(font);
            card.numSongsText.setFont(font);
            card.numSongsText.setCharacterSize(14);
            card.numSongsText.setFillColor(sf::Color(100, 100, 100));
            card.numSongsText.setString(to_string(s.getPlaylistSize()) + " songs");//number of songs per playlist, number of lines in playlist txt

            card.rmvButton.setRadius({15.f});
            card.rmvButton.setFillColor(sf::Color(30, 30, 30));
            card.rmvButton.setOutlineColor(sf::Color(60, 60, 60));
            card.rmvButton.setOutlineThickness(1.f);

            cards.push_back(card);
        }

        float totalHeight = cards.size() * (cardHeight + cardSpacing);
        float visibleHeight = listBottom - listTop;
        maxScroll = max(0.f, totalHeight - visibleHeight);
    }

    void scroll(float delta)
    {
        scrollOffset += delta * 30.f;//speed
        scrollOffset = max(0.f, min(scrollOffset, maxScroll));
    }

    int getClickedIndex(sf::Vector2f mousePos)
    {
        for(int i = 0; i < cards.size(); i++)
        {
            if(cards[i].box.getGlobalBounds().contains(mousePos))
            {
                return i;
            }
        }
        return -1;
    }

    int getRmvClickedIndex(sf::Vector2f mousePos)
    {
        for(int i = 0; i < cards.size(); i++)
        {
            if(cards[i].rmvButton.getGlobalBounds().contains(mousePos))
            {
                return i;
            }
        }
        return -1;
    }

    void draw(sf::RenderWindow& window)
    {
        float clipTop = listTop - 2.f;//shows top box outline
        
        sf::FloatRect viewport
        (
            {0.f, clipTop / 900.f},
            {1.f, (listBottom - clipTop) / 900.f}
        );

        sf::View listView
        (
            {300.f, listTop + (listBottom - listTop) / 2.f + scrollOffset},//center
            {600.f, listBottom - clipTop}//size
        );
        listView.setViewport(viewport);
        window.setView(listView);

        for(int i = 0; i < cards.size(); i++)
        {
            float xPos = 20.f;

            cards[i].box.setPosition({xPos, listTop + i * (cardHeight + cardSpacing)});
            cards[i].titleText.setPosition({xPos + 10.f, listTop + i * (cardHeight + cardSpacing) + 8.f});
            cards[i].numSongsText.setPosition({xPos + 10.f, listTop + i * (cardHeight + cardSpacing) + 34.f});
            
            window.draw(cards[i].box);
            window.draw(cards[i].titleText);
            window.draw(cards[i].numSongsText);
            
            //remove mode, if rmvButton is clicked from addRmvButtons 
            if(removeMode == true)
            {
                cards[i].rmvButton.setPosition({xPos + 520.f, listTop + i * (cardHeight + cardSpacing) + 15.f});
                window.draw(cards[i].rmvButton);

                //highlight if this card is selected
                auto it = find(toBeRemoved.begin(), toBeRemoved.end(), i);
                if(it != toBeRemoved.end())
                {
                    cards[i].rmvButton.setFillColor(sf::Color(60, 60, 60));
                } 
                else
                {
                    cards[i].rmvButton.setFillColor(sf::Color(30, 30, 30));
                }
            }
            else
            {
                cards[i].rmvButton.setFillColor(sf::Color(60, 60, 60));  // reset on exit
            }
        }
        //resets to default view
        window.setView(window.getDefaultView());
    }
};
//add and remove buttons
struct playlistManagerAddRmvButtons
{
    sf::CircleShape add;
    sf::RectangleShape upPlus;
    sf::RectangleShape sidePlus;
    sf::CircleShape rmv;
    sf::RectangleShape sideMinus;
    sf::RectangleShape lCheck;
    sf::RectangleShape rCheck;
    bool rmvMode = false;

    playlistManagerAddRmvButtons()
    {
        float radius = 30.f;
        //add button circle
        add.setRadius({radius});
        add.setFillColor(sf::Color(30, 30, 30));
        add.setOutlineColor(sf::Color(60, 60, 60));
        add.setOutlineThickness(1.f);
        add.setPosition({60.f, 130.f});
        add.setOrigin({radius,radius});

        //add button top plus
        upPlus.setFillColor(sf::Color(150,150,150));
        upPlus.setPosition({60.f,130.f});
        upPlus.setSize({10.f,30.f});
        upPlus.setOrigin({5.f,15.f});

        //add button side plus
        sidePlus.setFillColor(sf::Color(150,150,150));
        sidePlus.setPosition({60.f,130.f});
        sidePlus.setSize({30.f,10.f});
        sidePlus.setOrigin({15.f,5.f});

        //remove button circle
        rmv.setRadius({radius});
        rmv.setFillColor(sf::Color(30, 30, 30));
        rmv.setOutlineColor(sf::Color(60, 60, 60));
        rmv.setOutlineThickness(1.f);
        rmv.setPosition({130.f, 130.f});
        rmv.setOrigin({radius,radius});

        //remove button side minus
        sideMinus.setFillColor(sf::Color(150,150,150));
        sideMinus.setPosition({130.f,130.f});
        sideMinus.setSize({30.f,10.f});
        sideMinus.setOrigin({15.f,5.f});

        //remove button check icon
        //lCheck
        lCheck.setSize({25.f,10.f});
        lCheck.setPosition({120.f,135.f});
        lCheck.setOrigin({12.5,5.f});
        lCheck.setRotation(sf::degrees(45.f));
        lCheck.setFillColor(sf::Color(150,150,150));

        //rCheck
        rCheck.setSize({35.f,10.f});
        rCheck.setPosition({130.f,135.f});
        rCheck.setOrigin({12.5,5.f});
        rCheck.setRotation(sf::degrees(-45.f));
        rCheck.setFillColor(sf::Color(150,150,150));
    }

    void handleEvent(const sf::Event& event)
    {

    }

    int isClicked(sf::Vector2f mousePos)
    {
        if(add.getGlobalBounds().contains(mousePos))
        {
            return 1;
        }

        if(rmv.getGlobalBounds().contains(mousePos))
        {
            return 2;
        }

        return 0;
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(add);
        window.draw(upPlus);
        window.draw(sidePlus);
        window.draw(rmv);
        
        //toggle between minus and check
        if(rmvMode == false)
        {
            window.draw(sideMinus);
        }
        else
        {
            window.draw(lCheck);
            window.draw(rCheck); 
        }
    }
};
//textbox
struct playlistManagerTextbox
{
    sf::Font font;
    sf::Text text;
    sf::Text search;
    sf::RectangleShape box;
    sf::CircleShape x;
    sf::RectangleShape xline1;
    sf::RectangleShape xline2;
    string input = "";
    bool isActive = false;
    bool wasCleared = false;//if x button is clicked set to true, used to reset song list in library

    playlistManagerTextbox() : text(font), search(font)
    {
        if(!font.openFromFile("consola.ttf"))
        {
            cout << "Failed to load font" << endl;
        }

        //texbox
        box.setSize({400.f, 50.f});
        box.setFillColor(sf::Color(30, 30, 30));
        box.setOutlineThickness(1.f);
        box.setOutlineColor(sf::Color(60, 60, 60));
        box.setPosition({170.f, 187.f});

        //text in texbox
        text.setCharacterSize(16);
        text.setFillColor(sf::Color::White);
        text.setPosition({175.f, 203.f});

        //text in textbox when not typing
        search.setCharacterSize(16);
        search.setFillColor(sf::Color(100,100,100));
        search.setPosition({175.f, 203.f});
        search.setString("Search...");

        //x icon's circle
        x.setRadius({15.f});
        x.setOrigin({15,15});
        x.setPosition({545.f,212.f});
        x.setFillColor(sf::Color(30,30,30));
        x.setOutlineColor(sf::Color(60,60,60));
        x.setOutlineThickness(1.f);

        //left slash
        xline1.setSize({20.f, 3.f});
        xline1.setFillColor(sf::Color(150, 150, 150));
        xline1.setOrigin({10.f, 1.5f});
        xline1.setPosition({545.f, 212.f});
        xline1.setRotation(sf::degrees(45.f));

        //right slash
        xline2.setSize({20.f, 3.f});
        xline2.setFillColor(sf::Color(150, 150, 150));
        xline2.setOrigin({10.f, 1.5f});
        xline2.setPosition({545.f, 212.f});
        xline2.setRotation(sf::degrees(-45.f));
    }

    void handleEvent(const sf::Event& event)
    {
        if(const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
        {
            sf::Vector2f mouse = {(float)click->position.x, (float)click->position.y};
            
            if(x.getGlobalBounds().contains(mouse))//check x circle
            {
                input = "";
                text.setString("");
                isActive = false;
                wasCleared = true;
                return;
            }

            isActive = box.getGlobalBounds().contains(mouse);
            //box.setOutlineColor(isActive ? sf::Color::White : sf::Color(60, 60, 60));//changes color of box
        }
        if(isActive)
        {
            if(const auto* keyPress = event.getIf<sf::Event::KeyPressed>())
            {
                //backspace
                if(keyPress->code == sf::Keyboard::Key::Backspace && !input.empty())
                {
                    input.pop_back();
                    text.setString(input);
                }
            }

            //entering characters
            if(const auto* typed = event.getIf<sf::Event::TextEntered>())
            {
                if(typed->unicode >= 32 && typed->unicode < 128)
                {
                    input += static_cast<char>(typed->unicode);
                    text.setString(input);
                }
            }
        }
    }

    string getString()
    {
        return input;
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(box);
        window.draw(text);
        if(input.empty())//only visible when text is NOT being entered
        {
            window.draw(search);
        }

        if(isActive == true)//only visible when text is being entered
        {
            window.draw(x);
            window.draw(xline1);
            window.draw(xline2);
        }
    }
};
//search and sort bar
struct playlistManagerSearchSort
{
    sf::RectangleShape backBox;
    sf::CircleShape search;
    sf::CircleShape magnifyTop;
    sf::RectangleShape maginifyHandle;
    sf::CircleShape sort;
    sf::ConvexShape sortTriangle{3};
    sf::RectangleShape sortHandle;
    sf::RectangleShape sortBox;
    bool sortBoxClicked = false;
    playlistManagerTextbox searchBox;//instance of textBox for the Search and Sort field

    playlistManagerSearchSort()
    {
        float radius = 30.f;
        
        //backBox rectangle
        backBox.setFillColor(sf::Color(20,20,20));
        backBox.setSize({560.f,80.f});
        backBox.setPosition({20.f,172.f});
        backBox.setOutlineColor(sf::Color(60, 60, 60));
        backBox.setOutlineThickness(1.f);

        //search circle
        search.setRadius(radius);
        search.setOrigin({radius,radius});
        search.setFillColor(sf::Color(30, 30, 30));//gray
        search.setOutlineColor(sf::Color(60, 60, 60));
        search.setOutlineThickness(1.f);
        search.setPosition({130.f, 212.f});

        //search maginifyTop
        magnifyTop.setRadius({10.f});
        magnifyTop.setOrigin({10.f,10.f});
        magnifyTop.setFillColor(sf::Color(30, 30, 30));
        magnifyTop.setOutlineColor(sf::Color(150, 150, 150));
        magnifyTop.setOutlineThickness(4.f);
        magnifyTop.setPosition({130.f, 207.f});

        //search maginifyHandle
        maginifyHandle.setFillColor(sf::Color(150,150,150));
        maginifyHandle.setPosition({128.f,220});
        maginifyHandle.setSize({4.f,13.f});

        //sort circle
        sort.setRadius(radius);
        sort.setOrigin({radius,radius});
        sort.setFillColor(sf::Color(30, 30, 30));//gray
        sort.setOutlineColor(sf::Color(60, 60, 60));
        sort.setOutlineThickness(1.f);
        sort.setPosition({60.f, 212.f});

        //sort triangle
        sortTriangle.setPoint(0, {0.f, 0.f});//top-left
        sortTriangle.setPoint(1, {30.f, 0.f});//top-right
        sortTriangle.setPoint(2, {15.f, 30.f});//bottom
        sortTriangle.setOrigin({15.f,15.f});
        sortTriangle.setFillColor(sf::Color(150,150,150));
        sortTriangle.setPosition({60.f,212.f});

        //sort handle
        sortHandle.setFillColor(sf::Color(150,150,150));
        sortHandle.setPosition({58.f,220.f});
        sortHandle.setSize({4.f,13.f});

        //sortBox
        sortBox.setFillColor(sf::Color(30,30,30));
        sortBox.setPosition({20.f,259.f});
        sortBox.setSize({560.f,264.f});
        sortBox.setOutlineColor(sf::Color(60,60,60));
        sortBox.setOutlineThickness(1.f);
    }

    //blocks input outside of sortBox while in "sort mode" (sortBoxClicked = true) WIP
    bool sortMode(const sf:: Event& event)
    {
        if(!sortBoxClicked)
        {
            return false;
        }

        if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
        {
            sf::Vector2f mouse(click->position.x, click->position.y);
            return sortBox.getGlobalBounds().contains(mouse);
        }

        return false;
    }
    
    void handleEvent(const sf::Event& event)
    {
        searchBox.handleEvent(event);

        //click
        if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
        {
            sf::Vector2f mouse = {(float)click->position.x, (float)click->position.y};

            if (sort.getGlobalBounds().contains(mouse))
            {
                if(sortBoxClicked == false)
                {
                    sortBoxClicked = true;
                }
                else
                {
                    sortBoxClicked = false;
                }
            }
        }
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(backBox);
        window.draw(search);
        window.draw(magnifyTop);
        window.draw(maginifyHandle);
        window.draw(sort);
        window.draw(sortTriangle);
        window.draw(sortHandle);

        if(sortBoxClicked == true)
        {
           window.draw(sortBox); 
        }
        
        searchBox.draw(window);
    }
};

//---library screen objects---

//Title displayed on library screen
struct libraryTitle
{
    sf::Font font;
    sf::Text text;

    libraryTitle() : text(font)
    {
        if(!font.openFromFile("consola.ttf"))
        {
            cout << "Failed to load font" << endl;
        }
        text.setFont(font);
        text.setCharacterSize(30);
        text.setFillColor(sf::Color::White);
        text.setOrigin({300.f,10.f});
        text.setPosition({300.f,10.f});
    }

    void update(const string& title)
    {
        text.setString(title);

        //centers text automatically on update
        sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin({bounds.position.x + bounds.size.x / 2.f, 0.f});
        text.setPosition({300.f, 10.f});
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(text);
    }
};
//list of songs displayed on library screen
struct librarySongList
{
    struct SongCard//individual song card in song list
    {
        sf::RectangleShape box;
        sf::Text titleText;
        sf::Text artistText;
        sf::CircleShape rmvButton;
        const Song* songRef = nullptr;

        SongCard(sf::Font& font) : titleText(font), artistText(font) {}
    };

    sf::Font font;
    vector<SongCard> cards;//vector of SongCard objects
    vector<int> toBeRemoved;//vector of songs to be removed
    float cardHeight = 60.f;
    float cardSpacing = 8.f;
    float listTop = 260.f;//top of list, was 200
    float listBottom = 720.f;//bottom of list, was 720

    float scrollOffset = 0.f;
    float maxScroll = 0.f;
    bool removeMode = false;

    librarySongList()
    {
        if(!font.openFromFile("consola.ttf"))
        {
            cout << "Failed to load font" << endl;
        }
    };

    void load(const vector<Song>& songs)
    {
        cards.clear();//clears initial vector objects, (cleans it residule SongCard objects)

        for(const Song& s : songs)
        {
            SongCard card(font);

            card.songRef = &s;

            card.box.setSize({560.f, cardHeight});
            card.box.setFillColor(sf::Color(20, 20, 20));
            card.box.setOutlineColor(sf::Color(60, 60, 60));
            card.box.setOutlineThickness(1.f);

            card.titleText = sf::Text(font);
            card.titleText.setFont(font);
            card.titleText.setCharacterSize(18);
            card.titleText.setFillColor(sf::Color::White);
            card.titleText.setString(s.title);

            card.artistText = sf::Text(font);
            card.artistText.setFont(font);
            card.artistText.setCharacterSize(14);
            card.artistText.setFillColor(sf::Color(100, 100, 100));
            card.artistText.setString(s.artist);

            card.rmvButton.setRadius({15.f});
            card.rmvButton.setFillColor(sf::Color(30, 30, 30));
            card.rmvButton.setOutlineColor(sf::Color(60, 60, 60));
            card.rmvButton.setOutlineThickness(1.f);

            cards.push_back(card);
        }

        float totalHeight = cards.size() * (cardHeight + cardSpacing);
        float visibleHeight = listBottom - listTop;
        maxScroll = max(0.f, totalHeight - visibleHeight);
    }

    void scroll(float delta)
    {
        scrollOffset += delta * 30.f; //speed
        scrollOffset = max(0.f, min(scrollOffset, maxScroll));
    }

    //WIP for later implimentation, for remving songs and playing them later
    int getClickedIndex(sf::Vector2f mousePos)
    {
        for(int i = 0; i < cards.size(); i++)
        {
            if(cards[i].box.getGlobalBounds().contains(mousePos))
            {
                return i;
            }
        }
        return -1;
    }

    int getRmvClickedIndex(sf::Vector2f mousePos)
    {
        for(int i = 0; i < cards.size(); i++)
        {
            if(cards[i].rmvButton.getGlobalBounds().contains(mousePos))
            {
                return i;
            }
        }
        return -1;
    }

    void draw(sf::RenderWindow& window)
    {
        float clipTop = listTop - 2.f;//shows top box outline
        
        sf::FloatRect viewport
        (
            {0.f, clipTop / 900.f},
            {1.f, (listBottom - clipTop) / 900.f}
        );

        sf::View listView
        (
            {300.f, listTop + (listBottom - listTop) / 2.f + scrollOffset},//center
            {600.f, listBottom - clipTop}//size
        );
        listView.setViewport(viewport);
        window.setView(listView);

        for(int i = 0; i < cards.size(); i++)
        {
            float xPos = 20.f;

            cards[i].box.setPosition({xPos, listTop + i * (cardHeight + cardSpacing)});
            cards[i].titleText.setPosition({xPos + 10.f, listTop + i * (cardHeight + cardSpacing) + 8.f});
            cards[i].artistText.setPosition({xPos + 10.f, listTop + i * (cardHeight + cardSpacing) + 34.f});
            
            window.draw(cards[i].box);
            window.draw(cards[i].titleText);
            window.draw(cards[i].artistText);
            
            //remove mode, if rmvButton is clicked from addRmvButtons 
            if(removeMode == true)
            {
                cards[i].rmvButton.setPosition({xPos + 520.f, listTop + i * (cardHeight + cardSpacing) + 15.f});
                window.draw(cards[i].rmvButton);

                //highlight if this card is selected
                auto it = find(toBeRemoved.begin(), toBeRemoved.end(), i);
                if(it != toBeRemoved.end())
                {
                    cards[i].rmvButton.setFillColor(sf::Color(60, 60, 60));
                } 
                else
                {
                    cards[i].rmvButton.setFillColor(sf::Color(30, 30, 30));
                }
            }
            else
            {
                cards[i].rmvButton.setFillColor(sf::Color(60, 60, 60));  // reset on exit
            }
        }
        //resets to default view
        window.setView(window.getDefaultView());
    }
};
//search bar
struct textBox
{
    sf::Font font;
    sf::Text text;
    sf::Text search;
    sf::RectangleShape box;
    sf::CircleShape x;
    sf::RectangleShape xline1;
    sf::RectangleShape xline2;
    string input = "";
    bool isActive = false;
    bool wasCleared = false;//if x button is clicked set to true, used to reset song list in library

    textBox() : text(font), search(font)
    {
        if(!font.openFromFile("consola.ttf"))
        {
            cout << "Failed to load font" << endl;
        }

        //texbox
        box.setSize({400.f, 50.f});
        box.setFillColor(sf::Color(30, 30, 30));
        box.setOutlineThickness(1.f);
        box.setOutlineColor(sf::Color(60, 60, 60));
        box.setPosition({170.f, 187.f});

        //text in texbox
        text.setCharacterSize(16);
        text.setFillColor(sf::Color::White);
        text.setPosition({175.f, 203.f});

        //text in textbox when not typing
        search.setCharacterSize(16);
        search.setFillColor(sf::Color(100,100,100));
        search.setPosition({175.f, 203.f});
        search.setString("Search...");

        //x icon's circle
        x.setRadius({15.f});
        x.setOrigin({15,15});
        x.setPosition({545.f,212.f});
        x.setFillColor(sf::Color(30,30,30));
        x.setOutlineColor(sf::Color(60,60,60));
        x.setOutlineThickness(1.f);

        //left slash
        xline1.setSize({20.f, 3.f});
        xline1.setFillColor(sf::Color(150, 150, 150));
        xline1.setOrigin({10.f, 1.5f});
        xline1.setPosition({545.f, 212.f});
        xline1.setRotation(sf::degrees(45.f));

        //right slash
        xline2.setSize({20.f, 3.f});
        xline2.setFillColor(sf::Color(150, 150, 150));
        xline2.setOrigin({10.f, 1.5f});
        xline2.setPosition({545.f, 212.f});
        xline2.setRotation(sf::degrees(-45.f));
    }

    void handleEvent(const sf::Event& event)
    {
        if(const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
        {
            sf::Vector2f mouse = {(float)click->position.x, (float)click->position.y};
            
            if(x.getGlobalBounds().contains(mouse))//check x circle
            {
                input = "";
                text.setString("");
                isActive = false;
                wasCleared = true;
                return;
            }

            isActive = box.getGlobalBounds().contains(mouse);
            //box.setOutlineColor(isActive ? sf::Color::White : sf::Color(60, 60, 60));//changes color of box
        }
        if(isActive)
        {
            if(const auto* keyPress = event.getIf<sf::Event::KeyPressed>())
            {
                //backspace
                if(keyPress->code == sf::Keyboard::Key::Backspace && !input.empty())
                {
                    input.pop_back();
                    text.setString(input);
                }
            }

            //entering characters
            if(const auto* typed = event.getIf<sf::Event::TextEntered>())
            {
                if(typed->unicode >= 32 && typed->unicode < 128)
                {
                    input += static_cast<char>(typed->unicode);
                    text.setString(input);
                }
            }
        }
    }

    string getString()
    {
        return input;
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(box);
        window.draw(text);
        if(input.empty())//only visible when text is NOT being entered
        {
            window.draw(search);
        }

        if(isActive == true)//only visible when text is being entered
        {
            window.draw(x);
            window.draw(xline1);
            window.draw(xline2);
        }
    }
};
//bar on top of librarySongList for sorting and searching
struct librarySearchSort
{
    sf::RectangleShape backBox;
    sf::CircleShape search;
    sf::CircleShape magnifyTop;
    sf::RectangleShape maginifyHandle;
    sf::CircleShape sort;
    sf::ConvexShape sortTriangle{3};
    sf::RectangleShape sortHandle;
    sf::RectangleShape sortBox;
    bool sortBoxClicked = false;
    textBox searchBox;//instance of textBox for the Search and Sort field

    librarySearchSort()
    {
        float radius = 30.f;
        
        //backBox rectangle
        backBox.setFillColor(sf::Color(20,20,20));
        backBox.setSize({560.f,80.f});
        backBox.setPosition({20.f,172.f});
        backBox.setOutlineColor(sf::Color(60, 60, 60));
        backBox.setOutlineThickness(1.f);

        //search circle
        search.setRadius(radius);
        search.setOrigin({radius,radius});
        search.setFillColor(sf::Color(30, 30, 30));//gray
        search.setOutlineColor(sf::Color(60, 60, 60));
        search.setOutlineThickness(1.f);
        search.setPosition({130.f, 212.f});

        //search maginifyTop
        magnifyTop.setRadius({10.f});
        magnifyTop.setOrigin({10.f,10.f});
        magnifyTop.setFillColor(sf::Color(30, 30, 30));
        magnifyTop.setOutlineColor(sf::Color(150, 150, 150));
        magnifyTop.setOutlineThickness(4.f);
        magnifyTop.setPosition({130.f, 207.f});

        //search maginifyHandle
        maginifyHandle.setFillColor(sf::Color(150,150,150));
        maginifyHandle.setPosition({128.f,220});
        maginifyHandle.setSize({4.f,13.f});

        //sort circle
        sort.setRadius(radius);
        sort.setOrigin({radius,radius});
        sort.setFillColor(sf::Color(30, 30, 30));//gray
        sort.setOutlineColor(sf::Color(60, 60, 60));
        sort.setOutlineThickness(1.f);
        sort.setPosition({60.f, 212.f});

        //sort triangle
        sortTriangle.setPoint(0, {0.f, 0.f});//top-left
        sortTriangle.setPoint(1, {30.f, 0.f});//top-right
        sortTriangle.setPoint(2, {15.f, 30.f});//bottom
        sortTriangle.setOrigin({15.f,15.f});
        sortTriangle.setFillColor(sf::Color(150,150,150));
        sortTriangle.setPosition({60.f,212.f});

        //sort handle
        sortHandle.setFillColor(sf::Color(150,150,150));
        sortHandle.setPosition({58.f,220.f});
        sortHandle.setSize({4.f,13.f});

        //sortBox
        sortBox.setFillColor(sf::Color(30,30,30));
        sortBox.setPosition({20.f,259.f});
        sortBox.setSize({560.f,264.f});
        sortBox.setOutlineColor(sf::Color(60,60,60));
        sortBox.setOutlineThickness(1.f);
    }

    //blocks input outside of sortBox while in "sort mode" (sortBoxClicked = true) WIP
    bool sortMode(const sf:: Event& event)
    {
        if(!sortBoxClicked)
        {
            return false;
        }

        if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
        {
            sf::Vector2f mouse(click->position.x, click->position.y);
            return sortBox.getGlobalBounds().contains(mouse);
        }

        return false;
    }
    
    void handleEvent(const sf::Event& event)
    {
        searchBox.handleEvent(event);

        //click
        if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
        {
            sf::Vector2f mouse = {(float)click->position.x, (float)click->position.y};

            if (sort.getGlobalBounds().contains(mouse))
            {
                if(sortBoxClicked == false)
                {
                    sortBoxClicked = true;
                }
                else
                {
                    sortBoxClicked = false;
                }
            }
        }
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(backBox);
        window.draw(search);
        window.draw(magnifyTop);
        window.draw(maginifyHandle);
        window.draw(sort);
        window.draw(sortTriangle);
        window.draw(sortHandle);

        if(sortBoxClicked == true)
        {
           window.draw(sortBox); 
        }
        
        searchBox.draw(window);
    }
};
//buttons for adding and removing songs
struct libraryAddRmvButtons
{
    sf::CircleShape add;
    sf::RectangleShape upPlus;
    sf::RectangleShape sidePlus;
    sf::CircleShape rmv;
    sf::RectangleShape sideMinus;
    sf::RectangleShape lCheck;
    sf::RectangleShape rCheck;
    bool rmvMode = false;

    libraryAddRmvButtons()
    {
        float radius = 30.f;
        //add button circle
        add.setRadius({radius});
        add.setFillColor(sf::Color(30, 30, 30));
        add.setOutlineColor(sf::Color(60, 60, 60));
        add.setOutlineThickness(1.f);
        add.setPosition({60.f, 130.f});
        add.setOrigin({radius,radius});

        //add button top plus
        upPlus.setFillColor(sf::Color(150,150,150));
        upPlus.setPosition({60.f,130.f});
        upPlus.setSize({10.f,30.f});
        upPlus.setOrigin({5.f,15.f});

        //add button side plus
        sidePlus.setFillColor(sf::Color(150,150,150));
        sidePlus.setPosition({60.f,130.f});
        sidePlus.setSize({30.f,10.f});
        sidePlus.setOrigin({15.f,5.f});

        //remove button circle
        rmv.setRadius({radius});
        rmv.setFillColor(sf::Color(30, 30, 30));
        rmv.setOutlineColor(sf::Color(60, 60, 60));
        rmv.setOutlineThickness(1.f);
        rmv.setPosition({130.f, 130.f});
        rmv.setOrigin({radius,radius});

        //remove button side minus
        sideMinus.setFillColor(sf::Color(150,150,150));
        sideMinus.setPosition({130.f,130.f});
        sideMinus.setSize({30.f,10.f});
        sideMinus.setOrigin({15.f,5.f});

        //remove button check icon
        //lCheck
        lCheck.setSize({25.f,10.f});
        lCheck.setPosition({120.f,135.f});
        lCheck.setOrigin({12.5,5.f});
        lCheck.setRotation(sf::degrees(45.f));
        lCheck.setFillColor(sf::Color(150,150,150));

        //rCheck
        rCheck.setSize({35.f,10.f});
        rCheck.setPosition({130.f,135.f});
        rCheck.setOrigin({12.5,5.f});
        rCheck.setRotation(sf::degrees(-45.f));
        rCheck.setFillColor(sf::Color(150,150,150));
    }

    void handleEvent(const sf::Event& event)
    {

    }

    int isClicked(sf::Vector2f mousePos)
    {
        if(add.getGlobalBounds().contains(mousePos))
        {
            return 1;
        }

        if(rmv.getGlobalBounds().contains(mousePos))
        {
            return 2;
        }

        return 0;
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(add);
        window.draw(upPlus);
        window.draw(sidePlus);
        window.draw(rmv);
        
        //toggle between minus and check
        if(rmvMode == false)
        {
            window.draw(sideMinus);
        }
        else
        {
            window.draw(lCheck);
            window.draw(rCheck); 
        }
    }
};

//---addToLibrary Screen objects---

//title
struct Title
{
    sf::Font font;
    sf::Text text;

    Title() : text(font)
    {
        if(!font.openFromFile("consola.ttf"))
        {
            cout << "Failed to load font" << endl;
        }
        text.setFont(font);
        text.setCharacterSize(30);
        text.setFillColor(sf::Color::White);
        text.setOrigin({300.f,10.f});
        text.setPosition({300.f,10.f});
        text.setString("Add Song To Library");

        //centers text automatically on update
        sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin({bounds.position.x + bounds.size.x / 2.f, 0.f});
        text.setPosition({300.f, 10.f});
    }

    void update(const string& title)
    {
        text.setString(title);
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(text);
    }
};
//back to library screen button
struct backButton
{
    sf::CircleShape button;
    sf::RectangleShape top;
    sf::RectangleShape bot;

    backButton()
    {
        //circle
        float radius = 30.f;
        button.setRadius({radius});
        button.setFillColor(sf::Color(30, 30, 30));
        button.setOutlineColor(sf::Color(60, 60, 60));
        button.setOutlineThickness(1.f);
        button.setPosition({radius + 20.f,radius + 20.f});
        button.setOrigin({radius,radius});

        //top
        top.setFillColor(sf::Color(150,150,150));
        top.setPosition({50.f,41.f});
        top.setOrigin({15.f,3.f});
        top.setSize({30.f,6.f});
        top.setRotation(sf::degrees(-45.f));

        //bot
        bot.setFillColor(sf::Color(150,150,150));
        bot.setPosition({50.f,59.f});
        bot.setOrigin({15.f,3.f});
        bot.setSize({30.f,6.f});
        bot.setRotation(sf::degrees(45.f));
    }

    void update()
    {

    }

    bool isClicked(sf::Vector2f mousePos)
    {
        return button.getGlobalBounds().contains(mousePos);
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(button);
        window.draw(top);
        window.draw(bot);
    }
};
//confirm adding new song to library
struct addToLibraryAddSongButton
{
    sf::CircleShape circle;
    sf::RectangleShape upPlus;
    sf::RectangleShape sidePlus;

    addToLibraryAddSongButton()//constructor
    {
        //circle
        float radius = 50.f;
        circle.setRadius(radius);
        circle.setFillColor(sf::Color(30, 30, 30));//gray
        circle.setOutlineColor(sf::Color(60, 60, 60));
        circle.setOutlineThickness(1.f);
        circle.setOrigin({radius, radius});//origin
        circle.setPosition({300.f, 655.f});//({300.f, 775.f});

        //add button top plus
        upPlus.setFillColor(sf::Color(150,150,150));
        upPlus.setPosition({300.f,655.f});
        upPlus.setSize({20.f,60.f});
        upPlus.setOrigin({10.f,30.f});

        //add button side plus
        sidePlus.setFillColor(sf::Color(150,150,150));
        sidePlus.setPosition({300.f,655.f});
        sidePlus.setSize({60.f,20.f});
        sidePlus.setOrigin({30.f,10.f});
    }

    bool isClicked(sf::Vector2f mousePos)
    {
        return circle.getGlobalBounds().contains(mousePos);
    }
   
    void draw(sf::RenderWindow& window)
    {
        window.draw(circle);
        window.draw(upPlus);
        window.draw(sidePlus);
    }    
};

//---addToPlaylistManager Screen objects---

//title of screen
struct addToPlaylistManagerTitle
{
    sf::Font font;
    sf::Text text;

    addToPlaylistManagerTitle() : text(font)
    {
        if(!font.openFromFile("consola.ttf"))
        {
            cout << "Failed to load font" << endl;
        }
        text.setFont(font);
        text.setCharacterSize(30);
        text.setFillColor(sf::Color::White);
        text.setOrigin({300.f,10.f});
        text.setPosition({300.f,10.f});
        text.setString("Create A New Playlist");

        //centers text automatically on update
        sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin({bounds.position.x + bounds.size.x / 2.f, 0.f});
        text.setPosition({300.f, 10.f});
    }

    void update(const string& title)
    {
        text.setString(title);
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(text);
    }
};
//back button
struct addToPlaylistManagerBackButton
{
    sf::CircleShape button;
    sf::RectangleShape top;
    sf::RectangleShape bot;

    addToPlaylistManagerBackButton()
    {
        //circle
        float radius = 30.f;
        button.setRadius({radius});
        button.setFillColor(sf::Color(30, 30, 30));
        button.setOutlineColor(sf::Color(60, 60, 60));
        button.setOutlineThickness(1.f);
        button.setPosition({radius + 20.f,radius + 20.f});
        button.setOrigin({radius,radius});

        //top
        top.setFillColor(sf::Color(150,150,150));
        top.setPosition({50.f,41.f});
        top.setOrigin({15.f,3.f});
        top.setSize({30.f,6.f});
        top.setRotation(sf::degrees(-45.f));

        //bot
        bot.setFillColor(sf::Color(150,150,150));
        bot.setPosition({50.f,59.f});
        bot.setOrigin({15.f,3.f});
        bot.setSize({30.f,6.f});
        bot.setRotation(sf::degrees(45.f));
    }

    void update()
    {

    }

    bool isClicked(sf::Vector2f mousePos)
    {
        return button.getGlobalBounds().contains(mousePos);
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(button);
        window.draw(top);
        window.draw(bot);
    }
};
//confirm adding a new playlist button
struct addToPlaylistManagerAddPlaylistButton
{
    sf::CircleShape circle;
    sf::RectangleShape upPlus;
    sf::RectangleShape sidePlus;

    addToPlaylistManagerAddPlaylistButton()//constructor
    {
        //circle
        float radius = 50.f;
        circle.setRadius(radius);
        circle.setFillColor(sf::Color(30, 30, 30));//gray
        circle.setOutlineColor(sf::Color(60, 60, 60));
        circle.setOutlineThickness(1.f);
        circle.setOrigin({radius, radius});//origin
        circle.setPosition({300.f, 655.f});//({300.f, 775.f});

        //add button top plus
        upPlus.setFillColor(sf::Color(150,150,150));
        upPlus.setPosition({300.f,655.f});
        upPlus.setSize({20.f,60.f});
        upPlus.setOrigin({10.f,30.f});

        //add button side plus
        sidePlus.setFillColor(sf::Color(150,150,150));
        sidePlus.setPosition({300.f,655.f});
        sidePlus.setSize({60.f,20.f});
        sidePlus.setOrigin({30.f,10.f});
    }

    bool isClicked(sf::Vector2f mousePos)
    {
        return circle.getGlobalBounds().contains(mousePos);
    }
   
    void draw(sf::RenderWindow& window)
    {
        window.draw(circle);
        window.draw(upPlus);
        window.draw(sidePlus);
    }    
};
//Texbox for new playlist title
struct addToPlaylistManagerNewTitleBox
{
    sf::Font font;
    sf::Text text;
    sf::Text search;
    sf::RectangleShape box;
    sf::CircleShape x;
    sf::RectangleShape xline1;
    sf::RectangleShape xline2;
    string input = "";
    bool isActive = false;
    bool wasCleared = false;//if x button is clicked set to true, used to reset song list in library

    addToPlaylistManagerNewTitleBox() : text(font), search(font)
    {
        if(!font.openFromFile("consola.ttf"))
        {
            cout << "Failed to load font" << endl;
        }

        //texbox
        box.setSize({400.f, 50.f});
        box.setFillColor(sf::Color(30, 30, 30));
        box.setOutlineThickness(1.f);
        box.setOutlineColor(sf::Color(60, 60, 60));
        box.setPosition({170.f, 187.f});

        //text in texbox
        text.setCharacterSize(16);
        text.setFillColor(sf::Color::White);
        text.setPosition({175.f, 203.f});

        //text in textbox when not typing
        search.setCharacterSize(16);
        search.setFillColor(sf::Color(100,100,100));
        search.setPosition({175.f, 203.f});
        search.setString("Enter Title...");

        //x icon's circle
        x.setRadius({15.f});
        x.setOrigin({15,15});
        x.setPosition({545.f,212.f});
        x.setFillColor(sf::Color(30,30,30));
        x.setOutlineColor(sf::Color(60,60,60));
        x.setOutlineThickness(1.f);

        //left slash
        xline1.setSize({20.f, 3.f});
        xline1.setFillColor(sf::Color(150, 150, 150));
        xline1.setOrigin({10.f, 1.5f});
        xline1.setPosition({545.f, 212.f});
        xline1.setRotation(sf::degrees(45.f));

        //right slash
        xline2.setSize({20.f, 3.f});
        xline2.setFillColor(sf::Color(150, 150, 150));
        xline2.setOrigin({10.f, 1.5f});
        xline2.setPosition({545.f, 212.f});
        xline2.setRotation(sf::degrees(-45.f));
    }

    void handleEvent(const sf::Event& event)
    {
        if(const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
        {
            sf::Vector2f mouse = {(float)click->position.x, (float)click->position.y};
            
            if(x.getGlobalBounds().contains(mouse))//check x circle
            {
                input = "";
                text.setString("");
                isActive = false;
                wasCleared = true;
                return;
            }

            isActive = box.getGlobalBounds().contains(mouse);
            //box.setOutlineColor(isActive ? sf::Color::White : sf::Color(60, 60, 60));//changes color of box
        }
        if(isActive)
        {
            if(const auto* keyPress = event.getIf<sf::Event::KeyPressed>())
            {
                //backspace
                if(keyPress->code == sf::Keyboard::Key::Backspace && !input.empty())
                {
                    input.pop_back();
                    text.setString(input);
                }
            }

            //entering characters
            if(const auto* typed = event.getIf<sf::Event::TextEntered>())
            {
                if(typed->unicode >= 32 && typed->unicode < 128)
                {
                    input += static_cast<char>(typed->unicode);
                    text.setString(input);
                }
            }
        }
    }

    string getString()
    {
        return input;
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(box);
        window.draw(text);
        if(input.empty())//only visible when text is NOT being entered
        {
            window.draw(search);
        }

        if(isActive == true)//only visible when text is being entered
        {
            window.draw(x);
            window.draw(xline1);
            window.draw(xline2);
        }
    }
};
//lefthand text for titleBox
struct addToPlaylistManagertitleBoxTitle
{
    sf::Font font;
    sf::Text text;

    addToPlaylistManagertitleBoxTitle() : text(font)
    {
        if(!font.openFromFile("consola.ttf"))
        {
            cout << "Failed to load font" << endl;
        }
        text.setFont(font);
        text.setCharacterSize(45);
        text.setFillColor(sf::Color::White);
        text.setOrigin({100.f,187.f});
        text.setPosition({120.f, 370.f});//120,387
    }

    void update(const string& title)
    {
        text.setString(title);
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(text);
    }    
};

//-----Screen Management-----
class ScreenManager;//forward declaration, just role with it
class Screen//Parent screen class, all screen objects inherit public properties from here
{
    public:
        virtual void handleEvent(const sf::Event& event, sf::RenderWindow& window) = 0;
        virtual void update() = 0;//called every frame that screen is active
        virtual void draw(sf::RenderWindow& window) = 0;//draw UI
        virtual void onEnter() {}//on enter state
        virtual void onExit() {}//on exit state
        virtual ~Screen() = default;

        ScreenManager* manager = nullptr;
        void setManager(ScreenManager* m)
        {
            manager = m;
        }

        navBar nav;
};

class ScreenManager//determines which UI screen is shown
{
public:
    Screen* current = nullptr;

    Screen* songScreen = nullptr;
    Screen* libraryScreen = nullptr;
    Screen* playlistManagerScreen = nullptr;
    Screen* addToLibraryScreen = nullptr;
    Screen* playlistScreen = nullptr;
    Screen* addToPlaylistScreen = nullptr;
    Screen* addToPlaylistManagerScreen = nullptr;

    void switchTo(Screen* screen)
    {
        if (current) 
        {
            current->onExit();
        }

        current = screen;

        if (current)
        {
            current->onEnter();
        } 
    }

    void handleEvent(const sf::Event& event, sf::RenderWindow& window) 
    {
        if(current) 
        {
            current->handleEvent(event, window);
        }
    }

    void update() 
    {
        if(current)
        {
            current->update();
        } 
    }

    void draw(sf::RenderWindow& window) 
    {
        if(current) 
        {
          current->draw(window);  
        }
    }
};

class SongScreen : public Screen//main screen
{
    MusicManager& player;//instance of MusicManager
    PlaylistManager& playlistManager;//instance of PlaylistManager

    playButton songPlayButton;//play Button on Song interface

    nextButton songNextButton;//next Button on Song interface

    previousButton songPreviousButton;//previous button on song interface

    progressBar songProgressBar;//progress bar on song interface

    playlistTitle songPlaylistTitle;//current playlist title on song interface

    songTitle songCurrentTitle;//title of song on song interface

    songArtist songCurrentArtist;//artist of song on song interface

    playlistNumSongs songPlaylistNumSongs;//displays current song / total songs in current playlist

    songBackButton songBackButton;//back button on song screen, goes to current playlist

    string currentPlaylistTitle = "";

public:
    SongScreen(MusicManager& p, PlaylistManager& pm)
        : player(p), playlistManager(pm) {}

    void setIsPlaying(bool state)//used to enable and disable playing from other screens
    {
        songPlayButton.isPlaying = state;
    }

    void setCurrentPlaylistTitle(const string& title)
    {
        currentPlaylistTitle = title;
    }

    void handleEvent(const sf::Event& event, sf::RenderWindow& window) override
    {
        //click
        if(const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
        {
            sf::Vector2f mouse = {(float)click->position.x, (float)click->position.y};

            //nav bar
            int navResult = nav.isClicked(mouse);
            if(navResult != 0)
            {
                if(navResult == 1)
                {
                    manager->switchTo(manager->libraryScreen);
                }
                if(navResult == 2)
                {
                    manager->switchTo(manager->playlistManagerScreen);
                }
                if(navResult == 3)
                {
                    manager->switchTo(manager->songScreen);
                }
                return;
            }

            //back button
            if(songBackButton.isClicked(mouse))
            {
                manager->switchTo(manager->playlistScreen);
            }

            //play button
            if(songPlayButton.isClicked(mouse))
            {
                if(player.getCurrentSong() == nullptr)//no cong as current
                {
                    player.playSong(playlistManager.getCurrent().current());
                    songPlayButton.isPlaying = true;
                }
                else if(player.isPlaying())//if playing than pause
                {
                    player.pause();
                    songPlayButton.isPlaying = false;
                }
                else//if paused than resume
                {
                    player.resume();
                    songPlayButton.isPlaying = true;
                }
            }

            //progrerss bar
            if(songProgressBar.isClicked(mouse))
            {
                songProgressBar.isDragging = true;
            }
                
            //next
            if(songNextButton.isClicked(mouse))
            {
                player.playSong(playlistManager.getCurrent().next());
                songPlayButton.isPlaying = true;
            }

            //previous
            if(songPreviousButton.isClicked(mouse))
            {
                player.playSong(playlistManager.getCurrent().previous());
                songPlayButton.isPlaying = true;
            }
        }

        if(const auto* release = event.getIf<sf::Event::MouseButtonReleased>())
        {
            if(songProgressBar.isDragging)
            {
                songProgressBar.isDragging = false;
                float mouseXPos = (float)release->position.x;
                float progress = (mouseXPos - 50.f) / songProgressBar.totalBarWidth;
                progress = max(0.f, min(1.f, progress));
                if(player.getCurrentSong() != nullptr)
                {
                    float newTime = progress * player.getCurrentSong()->lengthSeconds;
                    player.seek(sf::seconds(newTime));
                }
            }
        }

        if(const auto* move = event.getIf<sf::Event::MouseMoved>())
        {
            if(songProgressBar.isDragging)
            {
                float mouseX = (float)move->position.x;
                float progress = (mouseX - 50.f) / songProgressBar.totalBarWidth;
                progress = max(0.f, min(1.f, progress));
                songProgressBar.currPoint.setPosition(sf::Vector2f(50.f + songProgressBar.totalBarWidth * progress, 625.f));
                songProgressBar.currBar.setSize(sf::Vector2f(songProgressBar.totalBarWidth * progress, songProgressBar.barHeight));
            }
        }
    }

    void update() override
    {
        if(player.isStopped() && player.getCurrentSong() != nullptr && songPlayButton.isPlaying)
        {
            player.playSong(playlistManager.getCurrent().next());
            songPlayButton.isPlaying = true;
        }

        if(player.getCurrentSong() != nullptr)
        {
            songCurrentTitle.update(player.getCurrentSong()->title);
            songCurrentArtist.update(player.getCurrentSong()->artist);
            songProgressBar.update(player.getOffset(), player.getCurrentSong()->lengthSeconds);
        }
        songPlaylistTitle.update(currentPlaylistTitle);
        songPlaylistNumSongs.update(playlistManager.getCurrent().getCurrentIndex(),playlistManager.getCurrent().getPlaylistSize());
    }

    void draw(sf::RenderWindow& window) override
    {
        //---screen specific---
        songPlayButton.draw(window);//play button

        songNextButton.draw(window);//next button

        songPreviousButton.draw(window);//previous button

        songProgressBar.draw(window);//progress bar

        songPlaylistTitle.draw(window);//current playlist title

        songCurrentTitle.draw(window);//current song title

        songCurrentArtist.draw(window);//current song artist

        songPlaylistNumSongs.draw(window);//counter at top right in song UI

        songBackButton.draw(window);//back to current playlist button

        //---universal---
        nav.SongButton.setOutlineColor(sf::Color(100,100,100));//while in state, indicate with color swap
        nav.draw(window);//navigation bar 
    }
};

class PlaylistScreen : public Screen//main screen
{
    MusicManager& player;//instance of MusicManager
    PlaylistManager& playlistManager;//instance of PlaylistManager
    Library& library;//instance of Library
    vector<const Song*> currentResults;

    plTitle title;//title
    plSongList plSongList;//scrollable list
    plAddRmvButtons addRmvButtons;//add and remove buttons
    plSearchSort searchSort;
    plPlayButton playButton;

    plBackButton backButton;//back to playlistManager screen

    public:
        PlaylistScreen(MusicManager& p, PlaylistManager& pm, Library& lib)
            : player(p), playlistManager(pm), library(lib) {}
    
    void onEnter() override
    {
        reloadList();
    }

    void reloadList()
    {
        plSongList.load(playlistManager.getCurrent().getTracks());
        currentResults = playlistManager.getCurrent().getTracks();
    }

    void handleEvent(const sf::Event& event, sf::RenderWindow& window) override
    {
        searchSort.handleEvent(event);

        if(searchSort.plSearchBox.wasCleared)
        {
            plSongList.load(playlistManager.getCurrent().getTracks());
            currentResults = playlistManager.getCurrent().getTracks();
            searchSort.plSearchBox.wasCleared = false;
        }

        //click
        if(const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
        {
            sf::Vector2f mouse = {(float)click->position.x, (float)click->position.y};

            //nav bar
            int navResult = nav.isClicked(mouse);
            if(navResult != 0)
            {
                if(navResult == 1)
                {
                    manager->switchTo(manager->libraryScreen);
                }
                if(navResult == 2)
                {
                    manager->switchTo(manager->playlistManagerScreen);
                }
                if(navResult == 3)
                {
                    manager->switchTo(manager->songScreen);
                }
                return;
            }

            //back button
            if(backButton.isClicked(mouse))
            {
                manager->switchTo(manager->playlistManagerScreen);
            }

            //play button
            if(playButton.isClicked(mouse))
            {
                playlistManager.getCurrent().setCurrentIndex(0);
                player.playSong(playlistManager.getCurrent().current());
                static_cast<SongScreen*>(manager->songScreen)->setIsPlaying(true);
                static_cast<SongScreen*>(manager->songScreen)->setCurrentPlaylistTitle(playlistManager.getCurrent().playlistTitle); // <-- add
                manager->switchTo(manager->songScreen);
            }

            //sort button
            if(searchSort.sort.getGlobalBounds().contains(mouse))
            {
                vector<const Song*> sorted = playlistManager.getCurrent().getTracks();

                sort(sorted.begin(), sorted.end(), [](const Song* a, const Song* b)
                {
                    return a->title < b->title;
                });

                playlistManager.getCurrent().reorder(sorted);
                playlistManager.savePlaylists();
                plSongList.load(sorted);
                currentResults = sorted;
            }

            //add button clicked
            int addRmvResult = addRmvButtons.isClicked(mouse);
            if(addRmvResult == 1)
            {
                manager->switchTo(manager->addToPlaylistScreen);
            }

            //remove mode toggle, rmv button clicked
            if(addRmvResult == 2)
            {
                if(!plSongList.removeMode)
                {
                    plSongList.removeMode = true;
                    addRmvButtons.rmvMode = true;
                    plSongList.toBeRemoved.clear();
                }
                else
                {
                    sort(plSongList.toBeRemoved.rbegin(), plSongList.toBeRemoved.rend());
                    for(int idx : plSongList.toBeRemoved)
                    {
                        playlistManager.getCurrent().remove(idx);
                    }
                        
                    plSongList.toBeRemoved.clear();
                    plSongList.removeMode = false;
                    addRmvButtons.rmvMode = false;
                    playlistManager.savePlaylists();
                    reloadList();
                }
                return;
            }

            //rmv button circle hits while in remove mode
            if(plSongList.removeMode)
            {
                sf::Vector2f listMouse = {mouse.x, mouse.y + plSongList.scrollOffset};

                int rmvClicked = plSongList.getRmvClickedIndex({listMouse});
                if(rmvClicked != -1)
                {
                    auto it = find(plSongList.toBeRemoved.begin(), plSongList.toBeRemoved.end(), rmvClicked);
                    if(it != plSongList.toBeRemoved.end())
                    {
                        plSongList.toBeRemoved.erase(it);
                    }
                    else
                    {
                        plSongList.toBeRemoved.push_back(rmvClicked);
                    }
                }
                return;
            }

            //click song to play it
            sf::Vector2f listMouse = {mouse.x, mouse.y - 60.f + plSongList.scrollOffset};
            int clicked = plSongList.getClickedIndex({listMouse.x, listMouse.y + 60.f});
            if(clicked != -1)
            {
                playlistManager.getCurrent().setCurrentIndex(clicked);//sets current playlist
                player.playSong(playlistManager.getCurrent().current());//plays clicked song
                manager->switchTo(manager->songScreen);//switches to song screen for current song
                static_cast<SongScreen*>(manager->songScreen)->setIsPlaying(true);//sets play button to isPlaying
                static_cast<SongScreen*>(manager->songScreen)-> setCurrentPlaylistTitle(playlistManager.getCurrent().playlistTitle);//updates the current playlist title for whatever song is playing
            }

            //click search button to search
            if(searchSort.search.getGlobalBounds().contains(mouse))
            {
                string query = searchSort.plSearchBox.getString();

                if(query.empty())
                {
                    plSongList.load(playlistManager.getCurrent().getTracks());
                    currentResults = playlistManager.getCurrent().getTracks();
                }
                else
                {
                    vector<const Song*> results;//results of search
                    for(const Song* s : playlistManager.getCurrent().getTracks())
                    {
                        if(s->title.find(query) != string::npos)
                        {
                            results.push_back(s);
                        }
                    }
                    plSongList.load(results);
                    currentResults = results;
                }
            }
        }

        //scroll
        if(const auto* scroll = event.getIf<sf::Event::MouseWheelScrolled>())
        {
            plSongList.scroll(-scroll->delta);
        }
    }

    void update() override
    {
        title.update(playlistManager.getCurrent().playlistTitle);
    }

    void draw(sf::RenderWindow& window) override
    {
        //---universal objects---
        nav.plButton.setOutlineColor(sf::Color(100,100,100));//while in state, indicate with color swap
        nav.draw(window);

        //---screen objects---
        title.draw(window);

        backButton.draw(window);

        plSongList.draw(window);

        addRmvButtons.draw(window);

        searchSort.draw(window);

        playButton.draw(window);
    }
};

class AddToPlaylistScreen : public Screen//sub screen
{
    MusicManager& player;//instance of MusicManager
    PlaylistManager& playlistManager;//instance of PlaylistManager
    Library& library;//instance of library

    addtoplTitle addToPlaylistTitle;//title
    addtoplBackButton addToPlaylistBackButton;//back button, top left
    addtoplSongList addToPlaylistSongList;//list of songs
    addtoplSearchSort addToPlaylistSearchSort;//search and sort buttons
    addtoplTextbox addToPlaylistTextbox;//textbox
    addtoplButton addToPlaylistAddButton;//button to toggle and confirm addMode
    addtoplConfirmButton addToPlaylistConfirmButton;//confirms current query of songs into playlist

    vector<Song> currentResults;//tracks whatever is searched in textbox

    public:
        AddToPlaylistScreen(MusicManager& p, PlaylistManager& pm, Library& lib)
        : player(p), playlistManager(pm), library(lib)
        {
            addToPlaylistSongList.load(lib.getSongs());//loads song library
            currentResults = vector<Song>(lib.getSongs().begin(), lib.getSongs().end());//load song library into display vector
        }

        void onEnter() override
        {
            //Reload in case library changed
            addToPlaylistSongList.load(library.getSongs());
            currentResults = vector<Song>(library.getSongs().begin(), library.getSongs().end());

            //Reset state
            addToPlaylistAddButton.addMode = false;
            addToPlaylistSongList.AddMode = false;
            addToPlaylistSongList.toBeAdded.clear();
        }

        void handleEvent(const sf::Event& event, sf::RenderWindow& window) override
        {
            addToPlaylistSearchSort.handleEvent(event);

            if(addToPlaylistSearchSort.searchBox.wasCleared)
            {
                addToPlaylistSongList.load(library.getSongs());
                currentResults = vector<Song>(library.getSongs().begin(), library.getSongs().end());
                addToPlaylistSearchSort.searchBox.wasCleared = false;
            }

            if(const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
            {
                sf::Vector2f mouse = {(float)click->position.x, (float)click->position.y};

                //nav bar
                int navResult = nav.isClicked(mouse);
                if(navResult != 0)
                {
                    if(navResult == 1)
                    {
                        manager->switchTo(manager->libraryScreen);
                    }
                    if(navResult == 2)
                    {
                        manager->switchTo(manager->playlistManagerScreen);
                    }
                    if(navResult == 3)
                    {
                        manager->switchTo(manager->songScreen);
                    }
                    return;
                }

                //back Button
                if(addToPlaylistBackButton.isClicked(mouse))
                {
                    manager->switchTo(manager->playlistScreen);
                }

                //add button, toggle addMode/confirm song additions
                if(addToPlaylistAddButton.isClicked(mouse))
                {
                    if(!addToPlaylistAddButton.addMode)//Enter addMode
                    {
                        addToPlaylistAddButton.addMode = true;
                        addToPlaylistSongList.AddMode = true;
                        addToPlaylistSongList.toBeAdded.clear();
                    }
                    else//leave addMode
                    {
                        addToPlaylistAddButton.addMode = false;
                        addToPlaylistSongList.AddMode = false;
                    }
                    return;
                }

                //confirm button
                if(addToPlaylistAddButton.addMode && addToPlaylistConfirmButton.isClicked(mouse))
                {
                    for(int idx : addToPlaylistSongList.toBeAdded)
                    {
                        for(const Song& s : library.getSongs())
                        {
                            if(s.filepath == currentResults[idx].filepath)
                            {
                                playlistManager.getCurrent().add(&s);
                                break;
                            }
                        }
                    }
                    playlistManager.savePlaylists();

                    //exit addMode
                    addToPlaylistAddButton.addMode = false;
                    addToPlaylistSongList.AddMode = false;
                    addToPlaylistSongList.toBeAdded.clear();

                    manager->switchTo(manager->playlistScreen);
                    return;     
                }

                //while in add mode, clicking add buttons on cards toggles selection
                if(addToPlaylistSongList.AddMode)
                {
                    sf::Vector2f listMouse = {mouse.x, mouse.y + addToPlaylistSongList.scrollOffset};
                    int addClicked = addToPlaylistSongList.getAddClickedIndex({listMouse});

                    if(addClicked != -1)
                    {
                        auto it = find(addToPlaylistSongList.toBeAdded.begin(),
                                    addToPlaylistSongList.toBeAdded.end(), addClicked);
                        if(it != addToPlaylistSongList.toBeAdded.end())
                        {
                            addToPlaylistSongList.toBeAdded.erase(it);//deselect
                        }
                        else
                        {
                            addToPlaylistSongList.toBeAdded.push_back(addClicked);//select
                        }
                        return;
                    }
                }

                //Search button
                if(addToPlaylistSearchSort.search.getGlobalBounds().contains(mouse))
                {
                    string query = addToPlaylistSearchSort.searchBox.getString();

                    if(query.empty())
                    {
                        addToPlaylistSongList.load(library.getSongs());
                        currentResults = vector<Song>(library.getSongs().begin(), library.getSongs().end());
                    }
                    else
                    {
                        vector<Song> results;
                        for(const Song& s : library.getSongs())
                        {
                            if(s.title.find(query) != string::npos)
                            {
                                results.push_back(s);
                            }
                        }
                        addToPlaylistSongList.load(results);
                        currentResults = results;
                    }
                }
            }

            //scroll
            if(const auto* scroll = event.getIf<sf::Event::MouseWheelScrolled>())
            {
                addToPlaylistSongList.scroll(-scroll->delta);
            }
        }

        void update() override
        {
            addToPlaylistTitle.update("Add Songs To Playlist");
        }

        void draw(sf::RenderWindow& window) override
        {
            //---screen objects---
            addToPlaylistTitle.draw(window);

            addToPlaylistBackButton.draw(window);

            addToPlaylistSongList.draw(window);

            addToPlaylistSearchSort.draw(window);

            addToPlaylistAddButton.draw(window);
            
            if(addToPlaylistAddButton.addMode == true)
            {
                addToPlaylistConfirmButton.draw(window);
            }
            
            //---universal objects---
            nav.plButton.setOutlineColor(sf::Color(100,100,100));//while in state, indicate with color swap
            nav.draw(window);
        }
};

class PlaylistManagerScreen : public Screen//main screen
{
    MusicManager& player;//instance of MusicManager
    PlaylistManager& playlistManager;//instance of PlaylistManager

    playlistManagerTitle title;
    playlistManagerList list;
    playlistManagerAddRmvButtons addRmvButtons;
    playlistManagerSearchSort searchSort;
    playlistManagerTextbox textbox;

    public:
        PlaylistManagerScreen(MusicManager& p, PlaylistManager& pm)
        : player(p), playlistManager(pm) {}

        void onEnter() override
        {
            list.load(playlistManager.getPlaylists());
        }

        void handleEvent(const sf::Event& event, sf::RenderWindow& window) override
        {
            searchSort.handleEvent(event);

            if(searchSort.searchBox.wasCleared)
            {
                list.load(playlistManager.getPlaylists());
                searchSort.searchBox.wasCleared = false;
            }

            //click
            if(const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
            {
                sf::Vector2f mouse = {(float)click->position.x, (float)click->position.y};

                int navResult = nav.isClicked(mouse);
                if(navResult != 0)
                {
                    if(navResult == 1)
                    {
                        manager->switchTo(manager->libraryScreen);
                    }
                    if(navResult == 2)
                    {
                        manager->switchTo(manager->playlistManagerScreen);
                    }
                    if(navResult == 3)
                    {
                        manager->switchTo(manager->songScreen);
                    }
                    return;
                }

                //addRmv buttons
                int addRmvResult = addRmvButtons.isClicked(mouse);

                //add button
                if(addRmvResult == 1)
                {
                    manager->switchTo(manager->addToPlaylistManagerScreen);//switches to addToPlaylistManager screen
                    return; 
                }

                //remove button
                if(addRmvResult == 2)
                {
                    if(!list.removeMode)
                    {
                        //entering remove mode
                        list.removeMode = true;//logical rmv mode change
                        addRmvButtons.rmvMode = true;//UI rmv mode change
                        list.toBeRemoved.clear();//clears anything in list that was there prior
                    }
                    else
                    {
                        sort(list.toBeRemoved.rbegin(), list.toBeRemoved.rend());
                        for(int idx : list.toBeRemoved)
                        {
                            playlistManager.removePlaylist(idx);
                        }

                        playlistManager.savePlaylists();

                        list.toBeRemoved.clear();
                        list.removeMode = false;
                        addRmvButtons.rmvMode = false;
                        list.load(playlistManager.getPlaylists());
                    }
                    return;
                }

                //rmv button circle hits while in remove mode
                if(list.removeMode)
                {
                    sf::Vector2f listMouse = {mouse.x, mouse.y + list.scrollOffset};
                    int rmvClicked = list.getRmvClickedIndex({listMouse});
                    if(rmvClicked != -1)
                    {
                        auto it = find(list.toBeRemoved.begin(), list.toBeRemoved.end(), rmvClicked);
                        if(it != list.toBeRemoved.end())
                        {
                            list.toBeRemoved.erase(it);
                        }
                        else
                        {
                            list.toBeRemoved.push_back(rmvClicked);
                        }
                    }
                    return;
                }

                //click a playlistCard to enter that playlist (only when NOT in remove mode)
                if(!list.removeMode)
                {
                    sf::Vector2f listMouse = {mouse.x, mouse.y - 60.f + list.scrollOffset};
                    int clicked = list.getClickedIndex({listMouse.x, listMouse.y + 60.f});
                    if(clicked != -1)
                    {
                        playlistManager.switchTo(clicked);
                        manager->switchTo(manager->playlistScreen);
                    }
                }

                //search
                if(searchSort.search.getGlobalBounds().contains(mouse))
                {
                    string query = searchSort.searchBox.getString();

                    if(query.empty())
                    {
                        list.load(playlistManager.getPlaylists());
                    }
                    else
                    {
                        vector<Playlist> results;
                        for(const Playlist& pl : playlistManager.getPlaylists())
                        {
                            if(pl.playlistTitle.find(query) != string::npos)
                            {
                                results.push_back(pl);
                            }
                        }
                        list.load(results);
                    }
                }
        }

            //scroll
            if(const auto* scroll = event.getIf<sf::Event::MouseWheelScrolled>())
            {
               list.scroll(-scroll->delta); 
            }
        }
        
        void update() override
        {
            title.update("All Playlists");
        }

        void draw(sf::RenderWindow& window) override
        {
            //---screen specific---
            title.draw(window);

            list.draw(window);

            addRmvButtons.draw(window);

            textbox.draw(window);

            searchSort.draw(window);

            //---universal---
            nav.plButton.setOutlineColor(sf::Color(100,100,100));//while in state, indicate with color swap
            nav.draw(window);//navigation bar 
        }
};

class AddToPlaylistManagerScreen : public Screen//sub screen
{
    MusicManager& player;//instance of MusicManager
    PlaylistManager& playlistManager;//instance of PlaylistManager
    Library& library;//instance of Library

    addToPlaylistManagerTitle title;
    addToPlaylistManagerBackButton backButton;
    addToPlaylistManagerAddPlaylistButton addButton;
    addToPlaylistManagerNewTitleBox titleBox;
    addToPlaylistManagertitleBoxTitle titleBoxTitle;

    public:
        AddToPlaylistManagerScreen(MusicManager& p, PlaylistManager& pm, Library& lib)
        : player(p), playlistManager(pm), library(lib)
        {

        }

        void handleEvent(const sf::Event& event, sf::RenderWindow& window) override
        {
            //textbox, has it's own handling
            titleBox.handleEvent(event);

            if(const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
            {
                sf::Vector2f mouse = {(float)click->position.x, (float)click->position.y};

                int navResult = nav.isClicked(mouse);
                if(navResult != 0)
                {
                    if(navResult == 1)
                    {
                        manager->switchTo(manager->libraryScreen);
                    }
                    if(navResult == 2)
                    {
                        manager->switchTo(manager->playlistManagerScreen);
                    }
                    if(navResult == 3)
                    {
                        manager->switchTo(manager->songScreen);
                    }
                    return;
                }

                //back Button
                if(backButton.isClicked(mouse))
                {
                    manager->switchTo(manager->playlistManagerScreen);
                }

                //add Button, name = the new PlaylistTitle
                if(addButton.isClicked(mouse) == true)
                {
                    //new playlist txt's name is whatever was in the titleBoxTitle field
                    string name = titleBox.input;//title taken from texbox
                    string folder = "playlists/";
                    string fileType = ".txt";
                    if(name == "")//no name entered
                    {
                        name = "newPlaylist";
                    }

                    string baseName = name;
                    string filePath = folder + name + fileType;

                    //if file already name already exists add add instance counter to it
                    int instanceCounter = 1;
                    while(filesystem::exists(filePath))
                    {
                        name = baseName + to_string(instanceCounter);//current name of new playlist
                        filePath = folder + name + fileType;//filepath of playlist
                        instanceCounter++;
                    }

                    //add new playlist (txt file) and reload the playlist list
                    ofstream file(filePath);
                    file.close();

                    playlistManager.createPlaylist(name);
                    playlistManager.savePlaylists();
                    manager->switchTo(manager->playlistManagerScreen);//onEnter() is called on screen swap which loads UI
                }
            }
        }

        void update() override
        {
            titleBoxTitle.update("Title:");
        }

        void draw(sf::RenderWindow& window) override
        {
            //---screen objects---
            title.draw(window);

            backButton.draw(window);

            addButton.draw(window);

            titleBox.draw(window);

            titleBoxTitle.draw(window);

            //---universal objects---
            nav.plButton.setOutlineColor(sf::Color(100,100,100));//while in state, indicate with color swap
            nav.draw(window);
        }
};

class LibraryScreen : public Screen//main screen
{
    MusicManager& player;//instance of MusicManager
    PlaylistManager& playlistManager;//instance of PlaylistManager
    Library& library;//instance of library
    vector<Song> currentResults;//tracks whatever is searched in textbox

    libraryTitle title;
    librarySongList songList;
    librarySearchSort searchSort;
    libraryAddRmvButtons addRmvButtons;

    public:
        LibraryScreen(MusicManager& p, PlaylistManager& pm, Library& lib)
        : player(p), playlistManager(pm), library(lib)
        {
            songList.load(lib.getSongs());//loads song library
            currentResults = vector<Song>(lib.getSongs().begin(), lib.getSongs().end());//load song library into display vector
        }

        void handleEvent(const sf::Event& event, sf::RenderWindow& window) override
        {
            searchSort.handleEvent(event);//handles input regardless of mouse input

            if(searchSort.searchBox.wasCleared)//resets songList after x button click
            {
                songList.load(library.getSongs());
                currentResults = vector<Song>(library.getSongs().begin(), library.getSongs().end());
                searchSort.searchBox.wasCleared = false;//reset wasCleared to false after it is clicked, flag
            }

            //click
            if(const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
            {
                sf::Vector2f mouse = {(float)click->position.x, (float)click->position.y};

                //nav bar
                int navResult = nav.isClicked(mouse);
                if(navResult != 0)
                {
                    if(navResult == 1)
                    {
                        manager->switchTo(manager->libraryScreen);
                    }
                    if(navResult == 2)
                    {
                        manager->switchTo(manager->playlistManagerScreen);
                    }
                    if(navResult == 3)
                    {
                        manager->switchTo(manager->songScreen);
                    }
                    return;
                }

                //addRmv buttons

                int addRmvResult = addRmvButtons.isClicked(mouse);

                //add button
                if(addRmvResult == 1)
                {
                    manager->switchTo(manager->addToLibraryScreen);//switches to addToLibrary screen
                    return; 
                }

                //remove button
                if(addRmvResult == 2)
                {
                    if(!songList.removeMode)
                    {
                        //entering remove mode
                        songList.removeMode = true;//logical rmv mode change
                        addRmvButtons.rmvMode = true;//UI rmv mode change
                        songList.toBeRemoved.clear();//clears anything in list that was there prior
                    }
                    else
                    {
                        sort(songList.toBeRemoved.rbegin(), songList.toBeRemoved.rend());
                        
                        for(int idx : songList.toBeRemoved)
                        {
                            // find the actual library pointer by filepath match
                            const Song* libSong = nullptr;
                            for(const Song& s : library.getSongs())
                            {
                                if(s.filepath == currentResults[idx].filepath)
                                {
                                    libSong = &s;
                                    break;
                                }
                            }

                            // remove from all playlists before the pointer dies
                            if(libSong != nullptr)
                            {
                                int savedIndex = playlistManager.getCurrentIndex();
                                for(int p = 0; p < (int)playlistManager.getPlaylists().size(); p++)
                                {
                                    playlistManager.switchTo(p);
                                    const auto& tracks = playlistManager.getCurrent().getTracks();
                                    for(int t = (int)tracks.size() - 1; t >= 0; t--)
                                    {
                                        if(tracks[t] == libSong)
                                        {
                                            playlistManager.getCurrent().remove(t);
                                        }
                                    }
                                }
                                playlistManager.switchTo(savedIndex);
                                playlistManager.savePlaylists();
                            }

                            const_cast<Library&>(library).remove(idx);
                            currentResults.erase(currentResults.begin() + idx);
                        }

                        songList.toBeRemoved.clear();
                        songList.removeMode = false;
                        addRmvButtons.rmvMode = false;
                        songList.load(currentResults);
                        playlistManager.reloadFromLibrary(library);
                        return;
                    }
                }

                //toggle selection on card click while in remove mode
                if(songList.removeMode)
                {
                    sf::Vector2f listMouse = {mouse.x, mouse.y + songList.scrollOffset};
                    int rmvClicked = songList.getRmvClickedIndex({listMouse});
                    
                    if(rmvClicked != -1)
                    {
                        //check if already selected
                        auto it = find(songList.toBeRemoved.begin(), songList.toBeRemoved.end(), rmvClicked);
                        if(it != songList.toBeRemoved.end())
                        {
                            songList.toBeRemoved.erase(it);//deselect
                        }                            
                        else
                        {
                            songList.toBeRemoved.push_back(rmvClicked);//select
                        }
                    }
                }

                //textBox
                if(searchSort.search.getGlobalBounds().contains(mouse))
                {
                    string query = searchSort.searchBox.getString();//whatever is typed into textbox
                    
                    if(query.empty())//if empty reload full list
                    {
                        songList.load(library.getSongs());
                        currentResults = vector<Song>(library.getSongs().begin(), library.getSongs().end());
                    }
                    else
                    {
                        vector<Song> results;
                        for(const Song& s : library.getSongs())
                        {
                            //checks if query appears in title or artist
                            //if(s.title.find(query) != string::npos || s.artist.find(query) != string::npos)

                            //checks if query is in any of the song titles
                            if(s.title.find(query) != string::npos)
                            {
                                results.push_back(s);
                            }
                        }
                        songList.load(results);//load filtered results
                        currentResults = results;
                    }
                }

                sf::Vector2f listMouse = {mouse.x, mouse.y - 60.f + songList.scrollOffset};
                int clicked = songList.getClickedIndex({listMouse.x, listMouse.y + 60.f});
                if(clicked != -1)
                {
                    //to be wired up later, 
                    cout << "Clicked: " << currentResults[clicked].title << endl;
                }
            }

            //scroll
            if(const auto* scroll = event.getIf<sf::Event::MouseWheelScrolled>())
            {
                songList.scroll(-scroll->delta);
            }
        }    

        void update() override
        {
            title.update("Library");
        }

        void draw(sf::RenderWindow& window) override
        {
            //---screen specific---
            title.draw(window);

            songList.draw(window);

            searchSort.draw(window);

            addRmvButtons.draw(window);

            //---universal---
            nav.libButton.setOutlineColor(sf::Color(100,100,100));//while in state, indicate with color swap
            nav.draw(window);//navigation bar 
        }
};

class AddToLibraryScreen : public Screen//sub screen
{
    MusicManager& player;//instance of MusicManager
    PlaylistManager& playlistManager;//instance of PlaylistManager
    Library& library;//instance of library

    Title addToLibraryTitle;//title
    backButton addToLibraryBackButton;//back button, top left
    addToLibraryAddSongButton addSongButton;//confirm song button

    public:
        
        AddToLibraryScreen(MusicManager& p, PlaylistManager& pm, Library& lib)
        : player(p), playlistManager(pm), library(lib)
        {

        }

        void handleEvent(const sf::Event& event, sf::RenderWindow& window) override
        {
            if(const auto* click = event.getIf<sf::Event::MouseButtonPressed>())
            {
                sf::Vector2f mouse = {(float)click->position.x, (float)click->position.y};

                int navResult = nav.isClicked(mouse);
                if(navResult != 0)
                {
                    if(navResult == 1)
                    {
                        manager->switchTo(manager->libraryScreen);
                    }
                    if(navResult == 2)
                    {
                        manager->switchTo(manager->playlistManagerScreen);
                    }
                    if(navResult == 3)
                    {
                        manager->switchTo(manager->songScreen);
                    }
                    return;
                }

                //back Button
                if(addToLibraryBackButton.isClicked(mouse))
                {
                    manager->switchTo(manager->libraryScreen);
                }
            }
        }

        void update() override
        {

        }

        void draw(sf::RenderWindow& window) override
        {
            //---screen objects---
            addToLibraryTitle.draw(window);

            addToLibraryBackButton.draw(window);

            addSongButton.draw(window);

            //---universal objects---
            nav.libButton.setOutlineColor(sf::Color(100,100,100));//while in state, indicate with color swap
            nav.draw(window);
        }
};

int main()
{
    //-----backend setup-----
    Library myLibrary("audio");//reads mp3 files from "audio" into it's vector

    PlaylistManager playlistManager;//determines which playlist to interact with

    //if everything breaks use this for to auto load library to the current playlist VVV
    
    /*
    for(const Song& s : myLibrary.getSongs())//loads all songs from library vector into current playlist, temp
    {
        playlistManager.getCurrent().add(&s);
    }
    */
    
    //use once playlist manager screen is working VVV
    playlistManager.loadPlaylists(myLibrary);

    MusicManager player;//music manager determines which song to interact with

    //Currently slashed out to remove autoplay
    //player.playSong(playlistManager.getCurrent().current());

    sf::RenderWindow window(sf::VideoMode({600, 900}), "Music Project");//create application window

    //-----screen setup-----
    LibraryScreen libraryScreen(player,playlistManager,myLibrary);//initialize library screen
    PlaylistManagerScreen playlistManagerScreen(player, playlistManager);//initialize playlistManager screen
    SongScreen songScreen(player, playlistManager);//initilaize song screen
    PlaylistScreen playlistScreen(player, playlistManager, myLibrary);//initialize playlists screen
    AddToPlaylistScreen addToPlaylistScreen(player,playlistManager, myLibrary);//initialize addToPlaylist screen
    AddToLibraryScreen addToLibraryScreen(player,playlistManager,myLibrary);//initilaize addToLibraryScreen
    AddToPlaylistManagerScreen addToPlaylistManagerScreen(player,playlistManager,myLibrary);//initialize addToPlaylistManagerScreen
    
    ScreenManager screenManager;//determines which screen is shown
    screenManager.songScreen = &songScreen;
    screenManager.playlistScreen = &playlistScreen;
    screenManager.playlistManagerScreen = &playlistManagerScreen;
    screenManager.libraryScreen = &libraryScreen;
    screenManager.addToPlaylistScreen = &addToPlaylistScreen;
    screenManager.addToLibraryScreen = &addToLibraryScreen;
    screenManager.addToPlaylistManagerScreen = &addToPlaylistManagerScreen;

    songScreen.setManager(&screenManager);
    playlistScreen.setManager(&screenManager);
    addToPlaylistScreen.setManager(&screenManager);
    playlistManagerScreen.setManager(&screenManager);
    libraryScreen.setManager(&screenManager);
    addToLibraryScreen.setManager(&screenManager);
    addToPlaylistManagerScreen.setManager(&screenManager);

    //default starting screen
    screenManager.switchTo(&playlistManagerScreen);//playlistManagerScreen , <<< for pasting back while testing

    //-----main logic-----
    while(window.isOpen())
    {
        while(const std::optional event = window.pollEvent())
        {
            if(event->is<sf::Event::Closed>())
            {
                window.close();
            }
            screenManager.handleEvent(*event, window);
        }

        screenManager.update();//updates every frame

        window.clear(sf::Color::Black);
        
        screenManager.draw(window);

        window.display();
    }
    return 0;
}