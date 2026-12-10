#include "ofApp.h"

int main() {
    ofGLFWWindowSettings settings;
    settings.setSize(760, 520);
    settings.resizable = false;
    ofCreateWindow(settings);
    ofRunApp(new ofApp());
}
