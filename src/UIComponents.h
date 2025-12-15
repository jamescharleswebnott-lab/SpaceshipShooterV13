#ifndef UICOMPONENTS_H
#define UICOMPONENTS_H

#include <SFML/Graphics.hpp>
#include <string>
#include <sstream>

// Text Input Field Component
class TextField {
public:
    sf::RectangleShape background;
    sf::Text displayText;
    sf::Text cursorText;
    std::string text;
    bool isActive;
    sf::Clock cursorBlink;
    size_t maxLength;

    TextField(const sf::Vector2f& position, const sf::Vector2f& size,
              const sf::Font& font, size_t maxLen = 20)
        : displayText(font), cursorText(font), text(""), isActive(false), maxLength(maxLen) {

        background.setSize(size);
        background.setPosition(position);
        background.setFillColor(sf::Color(50, 50, 50, 200));
        background.setOutlineThickness(2.f);
        background.setOutlineColor(sf::Color::White);

        displayText.setCharacterSize(24);
        displayText.setFillColor(sf::Color::White);
        displayText.setPosition({position.x + 10.f, position.y + 10.f});

        cursorText.setString("|");
        cursorText.setCharacterSize(24);
        cursorText.setFillColor(sf::Color::White);
    }

    void setActive(bool active) {
        isActive = active;
        if (active) {
            background.setOutlineColor(sf::Color::Cyan);
        } else {
            background.setOutlineColor(sf::Color::White);
        }
    }

    bool contains(const sf::Vector2f& point) const {
        return background.getGlobalBounds().contains(point);
    }

    void handleInput(const sf::Event::TextEntered& textEvent) {
        if (!isActive) return;

        if (textEvent.unicode == 8 && !text.empty()) { // Backspace
            text.pop_back();
        } else if (textEvent.unicode >= 32 && textEvent.unicode < 127 && text.length() < maxLength) {
            text += static_cast<char>(textEvent.unicode);
        }

        displayText.setString(text);
    }

    void draw(sf::RenderWindow& window) {
        window.draw(background);
        window.draw(displayText);

        // Draw blinking cursor if active
        if (isActive && cursorBlink.getElapsedTime().asSeconds() < 0.5f) {
            sf::FloatRect textBounds = displayText.getGlobalBounds();
            cursorText.setPosition({textBounds.position.x + textBounds.size.x + 5.f,
                                   displayText.getPosition().y});
            window.draw(cursorText);
        }

        if (cursorBlink.getElapsedTime().asSeconds() > 1.0f) {
            cursorBlink.restart();
        }
    }

    std::string getText() const {
        return text;
    }

    void setText(const std::string& newText) {
        text = newText;
        displayText.setString(text);
    }
};

// Slider Component
class Slider {
public:
    sf::RectangleShape track;
    sf::RectangleShape handle;
    sf::Text valueText;
    float minValue;
    float maxValue;
    float currentValue;
    bool isDragging;

    Slider(const sf::Vector2f& position, float width,
           const sf::Font& font, float min = 0.f, float max = 100.f)
        : valueText(font), minValue(min), maxValue(max),
          currentValue((min + max) / 2.f), isDragging(false) {

        // Track
        track.setSize({width, 10.f});
        track.setPosition(position);
        track.setFillColor(sf::Color(100, 100, 100));
        track.setOutlineThickness(1.f);
        track.setOutlineColor(sf::Color::White);

        // Handle
        handle.setSize({20.f, 30.f});
        handle.setFillColor(sf::Color::Cyan);
        handle.setOutlineThickness(2.f);
        handle.setOutlineColor(sf::Color::White);
        updateHandlePosition();

        // Value text
        valueText.setCharacterSize(18);
        valueText.setFillColor(sf::Color::White);
        updateValueText();
    }

    void setValue(float value) {
        currentValue = std::max(minValue, std::min(value, maxValue));
        updateHandlePosition();
        updateValueText();
    }

    float getValue() const {
        return currentValue;
    }

    void updateHandlePosition() {
        float trackWidth = track.getSize().x;
        float percentage = (currentValue - minValue) / (maxValue - minValue);
        float handleX = track.getPosition().x + (trackWidth * percentage) - 10.f;
        float handleY = track.getPosition().y - 10.f;
        handle.setPosition({handleX, handleY});
    }

    void updateValueText() {
        std::stringstream ss;
        ss << static_cast<int>(currentValue);
        valueText.setString(ss.str());
        sf::FloatRect textBounds = valueText.getLocalBounds();
        valueText.setPosition({
            handle.getPosition().x + 10.f - textBounds.size.x / 2.f,
            handle.getPosition().y - 25.f
        });
    }

    bool handleMousePressed(const sf::Vector2f& mousePos) {
        if (handle.getGlobalBounds().contains(mousePos)) {
            isDragging = true;
            return true;
        }
        // Also allow clicking on track
        if (track.getGlobalBounds().contains(mousePos)) {
            updateValueFromPosition(mousePos.x);
            isDragging = true;
            return true;
        }
        return false;
    }

    void handleMouseReleased() {
        isDragging = false;
    }

    void handleMouseMoved(const sf::Vector2f& mousePos) {
        if (isDragging) {
            updateValueFromPosition(mousePos.x);
        }
    }

    void updateValueFromPosition(float mouseX) {
        float trackX = track.getPosition().x;
        float trackWidth = track.getSize().x;
        float percentage = (mouseX - trackX) / trackWidth;
        percentage = std::max(0.f, std::min(1.f, percentage));
        setValue(minValue + (maxValue - minValue) * percentage);
    }

    void draw(sf::RenderWindow& window) {
        window.draw(track);
        window.draw(handle);
        window.draw(valueText);
    }
};

// Selection Grid Component (for skins/backgrounds)
class SelectionGrid {
public:
    std::vector<sf::RectangleShape> boxes;
    std::vector<sf::Text> labels;
    int selectedIndex;
    sf::Vector2f position;
    float boxSize;
    float spacing;

    SelectionGrid(const sf::Vector2f& pos, float size, float gap,
                  int count, const sf::Font& font)
        : position(pos), boxSize(size), spacing(gap), selectedIndex(0) {

        for (int i = 0; i < count; ++i) {
            sf::RectangleShape box;
            box.setSize({boxSize, boxSize});
            box.setPosition({position.x + i * (boxSize + spacing), position.y});
            box.setFillColor(sf::Color(80, 80, 80, 200));
            box.setOutlineThickness(3.f);
            box.setOutlineColor(sf::Color::White);
            boxes.push_back(box);

            sf::Text label(font);
            label.setString(std::to_string(i + 1));
            label.setCharacterSize(20);
            label.setFillColor(sf::Color::White);
            sf::FloatRect textBounds = label.getLocalBounds();
            label.setPosition({
                box.getPosition().x + boxSize/2.f - textBounds.size.x/2.f,
                box.getPosition().y + boxSize + 5.f
            });
            labels.push_back(label);
        }

        updateSelection();
    }

    void setSelected(int index) {
        if (index >= 0 && index < static_cast<int>(boxes.size())) {
            selectedIndex = index;
            updateSelection();
        }
    }

    void updateSelection() {
        for (size_t i = 0; i < boxes.size(); ++i) {
            if (static_cast<int>(i) == selectedIndex) {
                boxes[i].setOutlineColor(sf::Color::Green);
                boxes[i].setOutlineThickness(5.f);
            } else {
                boxes[i].setOutlineColor(sf::Color::White);
                boxes[i].setOutlineThickness(3.f);
            }
        }
    }

    int handleClick(const sf::Vector2f& mousePos) {
        for (size_t i = 0; i < boxes.size(); ++i) {
            if (boxes[i].getGlobalBounds().contains(mousePos)) {
                setSelected(static_cast<int>(i));
                return selectedIndex;
            }
        }
        return -1;
    }

    void draw(sf::RenderWindow& window) {
        for (auto& box : boxes) {
            window.draw(box);
        }
        for (auto& label : labels) {
            window.draw(label);
        }
    }

    // Draw with preview sprites
    void drawWithPreviews(sf::RenderWindow& window, const std::vector<sf::Sprite>& previews) {
        for (size_t i = 0; i < boxes.size(); ++i) {
            window.draw(boxes[i]);
            if (i < previews.size()) {
                window.draw(previews[i]);
            }
            window.draw(labels[i]);
        }
    }
};

#endif // UICOMPONENTS_H
