#pragma once

#include "ofMain.h"
#include "CountryData.h"
#include "CountryRequest.h"
#include <chrono>
#include <deque>
#include <future>

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void draw() override;
    void update() override;
    void keyPressed(ofKeyEventArgs& event) override;
    void mousePressed(int x, int y, int button) override;

private:
    void search();
    void drawLabel(const std::string& label, const std::string& value, int y);
    void drawText(const std::string& text, int x, int y, int width);

    using Clock = std::chrono::steady_clock;
    std::future<CountryResponse> pendingSearch;
    std::deque<Clock::time_point> recentRequests;
    Clock::time_point retryAfter = Clock::time_point::min();
    std::string caBundle;
    ofTrueTypeFont font;
    ofTrueTypeFont titleFont;
    ofRectangle searchButton{570, 156, 142, 52};
    std::string query;
    std::string apiKey;
    SearchResult result{SearchState::Idle, "Try Somalia, Japan or United Kingdom."};
};
