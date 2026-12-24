#ifndef ANT_PROJECT_UI_RENDERER_HPP
#define ANT_PROJECT_UI_RENDERER_HPP

#include "../engine/simulation.hpp"

#include <iostream>
#include <optional>
#include <ostream>
#include <string>
#include <vector>

class ConsoleViewer : public IViewer {

    public:
        explicit ConsoleViewer(int renderEveryNHours = 24, int mapRadius = 0, std::ostream& out = std::cout);

        void render(const Grid& grid, const Colony& colony, int currentHour) override;

        bool isOpen() const override { 
            return open_; 
        }

    private:
        void printInitialSummary(const Grid& grid);
        void printReport(const Grid& grid, const Colony& colony, int currentHour);
        void printMap(const Grid& grid, const Colony& colony);

        int renderEveryNHours_;
        int mapRadius_;
        std::ostream& out_;

        bool open_ = true;
        bool initialSummaryPrinted_ = false;
        std::optional<int> lastRenderedHour_;
};

#ifdef USE_SFML
#include <SFML/Graphics.hpp>
#include <array>
#include <cstddef>
#include <vector>

enum class OverlayMode {
    NONE,
    PHEROMONES,
    TRAFFIC
};

class SfmlViewer : public IViewer {
    public:
        SfmlViewer(int gridWidth, int gridHeight, int cellSize = 8);

        void render(const Grid& grid, const Colony& colony, int currentHour) override;

        bool isOpen() const override {
            return window_.isOpen();
        }

        int getStepsPerFrame() const override;
        bool isPaused() const;
        void requestScreenshot(const std::string& path);
        void setOverlayMode(OverlayMode mode);
        void setFogEnabled(bool enabled);

    private:
        struct CachedCell {
            CellType type = CellType::EMPTY;
            std::size_t slot = 0;
        };

        void initializeGeometry(int width, int height);
        void updateGeometry(const Grid& grid);
        void appendCell(std::size_t index, CellType type);
        void removeCell(std::size_t index);
        void updateViewSize();
        void resetView();
        void processEvents();
        void handleKey(sf::Keyboard::Key key);
        void changeSpeed(int delta);
        void updateAnts(const Colony& colony);
        void initializeOverlay();
        void updateOverlay(const Grid& grid, double pheromoneSaturation);
        sf::Color overlayColor(const Grid& grid, const Position& pos, double pheromoneSaturation) const;
        void drawPanel(const Grid& grid, const Colony& colony, int currentHour);
        void drawLegend(float top);
        std::string describeColony(const Colony& colony, int currentHour) const;
        std::string describeHoveredCell(const Grid& grid, const Colony& colony) const;
        std::optional<Position> hoveredCell() const;
        bool isOverMap(sf::Vector2i pixel) const;
        void appendAnt(AntRole role, const Position& pos, float scale, sf::Color halo);

        int cellSize_;
        int gridWidth_ = 0;
        int gridHeight_ = 0;
        bool geometryInitialized_ = false;

        sf::RenderWindow window_;
        std::array<sf::Texture, 4> textures_;
        std::array<sf::VertexArray, 4> geometry_;
        std::array<std::vector<std::size_t>, 4> batchCells_;
        std::array<std::size_t, 4> batchSizes_{};
        std::vector<CachedCell> cachedCells_;
        std::array<sf::Texture, 5> antTextures_;
        std::array<std::vector<sf::Vertex>, 5> antVertices_;
        std::vector<sf::Vertex> haloVertices_;
        std::vector<sf::Vertex> overlayVertices_;
        OverlayMode overlayMode_ = OverlayMode::PHEROMONES;
        bool fogEnabled_ = true;
        bool overlayDirty_ = true;
        std::optional<int> lastOverlayHour_;
        sf::View view_;
        float zoom_ = 1.f;
        bool dragging_ = false;
        sf::Vector2i previousMousePosition_;
        std::optional<int> lastTitleHour_;
        std::optional<std::string> pendingScreenshot_;
        sf::Font font_;
        sf::Text text_;
        sf::View panelView_;
        std::vector<sf::Vertex> panelVertices_;
        int exploredCells_ = 0;
        std::size_t speedIndex_ = 2;
        bool paused_ = false;
        bool stepRequested_ = false;
        int currentHour_ = 0;
};

#endif

#endif
