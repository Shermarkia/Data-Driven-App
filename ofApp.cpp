#include "ofApp.h"

#include <cstdlib>
#include <exception>
#include <system_error>

namespace {
constexpr auto requestWindow = std::chrono::seconds(10);
constexpr std::size_t requestLimit = 20;

const ofColor background(12, 23, 38);
const ofColor panel(22, 40, 59);
const ofColor ink(235, 246, 250);
const ofColor muted(159, 183, 199);
const ofColor accent(114, 227, 196);

void popCharacter(std::string& text) {
    if (text.empty()) {
        return;
    }
    auto start = text.size() - 1;
    while (start > 0 && (static_cast<unsigned char>(text[start]) & 0xC0) == 0x80) {
        --start;
    }
    text.erase(start);
}
}

void ofApp::setup() {
    ofSetWindowTitle("Country Facts");
    ofSetFrameRate(60);
    ofBackground(background);
    ofTrueTypeFontSettings bodySettings("DejaVuSans.ttf", 14);
    bodySettings.addRanges(ofAlphabet::Latin);
    font.load(bodySettings);
    ofTrueTypeFontSettings titleSettings = bodySettings;
    titleSettings.fontSize = 32;
    titleFont.load(titleSettings);
    if (const char* key = std::getenv("REST_COUNTRIES_API_KEY")) {
        apiKey = trim(key);
    }
    caBundle = ofToDataPath("cacert.pem", true);
}

void ofApp::drawText(const std::string& text, int x, int y, int width) {
    if (!font.isLoaded()) {
        ofDrawBitmapString(text.substr(0, width / 8), x, y);
        return;
    }
    std::string visible = text;
    if (font.stringWidth(visible) > width) {
        while (!visible.empty() && font.stringWidth(visible + "...") > width) {
            popCharacter(visible);
        }
        visible += "...";
    }
    font.drawString(visible, x, y);
}

void ofApp::drawLabel(const std::string& label, const std::string& value, int y) {
    ofSetColor(muted);
    drawText(label, 74, y, 142);
    ofSetColor(ink);
    drawText(value, 230, y, 450);
}

void ofApp::draw() {
    ofSetColor(ink);
    if (titleFont.isLoaded()) {
        titleFont.drawString("Country Facts", 48, 88);
    } else {
        ofDrawBitmapString("Country Facts", 48, 88);
    }
    ofSetColor(muted);
    drawText("Country name", 48, 142, 480);

    ofSetColor(accent);
    ofDrawRectRounded(48, 156, 506, 52, 10);
    ofSetColor(panel);
    ofDrawRectRounded(49, 157, 504, 50, 9);
    ofSetColor(query.empty() ? muted : ink);
    drawText(query.empty() ? "Enter a country name" : query, 66, 189, 468);

    ofSetColor(result.state == SearchState::Loading ? muted : accent);
    ofDrawRectRounded(searchButton, 10);
    ofSetColor(background);
    drawText(result.state == SearchState::Loading ? "Searching" : "Search", 594, 189, 110);

    ofSetColor(panel);
    ofDrawRectRounded(48, 236, 664, 212, 14);
    if (result.state == SearchState::Found) {
        ofSetColor(accent);
        drawText(result.country.name, 74, 276, 610);
        drawLabel("Capital", result.country.capitals, 323);
        drawLabel("Population", result.country.population, 362);
        drawLabel("Currency", result.country.currencies, 401);
        ofSetColor(muted);
        drawText(result.message, 74, 431, 610);
    } else {
        ofSetColor(result.state == SearchState::Error ? ofColor(255, 184, 167) : muted);
        drawText(result.message, 74, 291, 610);
    }

    ofSetColor(muted);
    drawText("Source: REST Countries", 48, 487, 330);
    drawText("Enter to search  |  Delete to clear", 375, 487, 337);
}

void ofApp::keyPressed(ofKeyEventArgs& event) {
    if (event.key == OF_KEY_RETURN) {
        search();
    } else if (result.state != SearchState::Loading) {
        if (event.key == OF_KEY_DEL) {
            query.clear();
            result = {SearchState::Idle, "Try Somalia, Japan or United Kingdom."};
        } else if (event.key == OF_KEY_BACKSPACE) {
            popCharacter(query);
        } else if (event.codepoint >= 32 && event.codepoint != 127 &&
                   event.codepoint <= 0x10FFFF && query.size() < 120) {
            ofUTF8Append(query, event.codepoint);
        }
    }
}

void ofApp::mousePressed(int x, int y, int button) {
    if (button == OF_MOUSE_BUTTON_LEFT && searchButton.inside(x, y)) {
        search();
    }
}

void ofApp::search() {
    if (result.state == SearchState::Loading) {
        return;
    }
    query = trim(query);
    if (query.empty()) {
        result = {SearchState::Idle, "Enter a country name before searching."};
        return;
    }
    if (apiKey.empty()) {
        result = {SearchState::Error, "Set REST_COUNTRIES_API_KEY before starting the app."};
        return;
    }

    const auto now = Clock::now();
    while (!recentRequests.empty() && now - recentRequests.front() >= requestWindow) {
        recentRequests.pop_front();
    }
    if (now < retryAfter || recentRequests.size() >= requestLimit) {
        result = {SearchState::Error, "Too many requests. Wait a few seconds and try again."};
        return;
    }

    try {
        pendingSearch = std::async(std::launch::async, fetchCountry, query, apiKey, caBundle);
        recentRequests.push_back(now);
        result = {SearchState::Loading, "Looking up " + query + "..."};
    } catch (const std::system_error&) {
        result = {SearchState::Error, "The search could not start. Try again."};
    }
}

void ofApp::update() {
    if (!pendingSearch.valid() ||
        pendingSearch.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
        return;
    }

    try {
        const auto response = pendingSearch.get();
        if (response.status == 429) {
            retryAfter = Clock::now() + requestWindow;
        }
        result = parseResponse(response.status, response.body);
    } catch (const std::exception&) {
        result = {SearchState::Error, "The search failed. Try again."};
    }
}
