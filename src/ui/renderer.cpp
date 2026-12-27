#include "renderer.hpp"

#include <array>
#include <iomanip>

#include "../models/ants/ant.hpp"
#include "../models/ants/slaver.hpp"
#include "../models/ants/worker.hpp"

namespace {

char cellSymbol(const Cell& cell) {
    switch (cell.getType()) {
        case CellType::OBSTACLE:
            return '#';
        case CellType::FOOD:
            return '*';
        case CellType::COLONY:
            return 'N';
        case CellType::EMPTY:
            break;
    }
    return cell.isExplored() ? '.' : ' ';
}

char antSymbol(AntRole role) {
    switch (role) {
        case AntRole::QUEEN:
            return 'Q';
        case AntRole::WORKER:
            return 'o';
        case AntRole::SCOUT:
            return 'e';
        case AntRole::SOLDIER:
            return 's';
        case AntRole::SLAVER:
            return 'X';
    }
    return '?';
}

}

ConsoleViewer::ConsoleViewer(int renderEveryNHours, int mapRadius, std::ostream& out)
    : renderEveryNHours_(renderEveryNHours > 0 ? renderEveryNHours : 1),
      mapRadius_(mapRadius > 0 ? mapRadius : 0),
      out_(out) {}

void ConsoleViewer::render(const Grid& grid, const Colony& colony, int currentHour) {
    if (currentHour % renderEveryNHours_ != 0 || lastRenderedHour_ == currentHour) {
        return;
    }
    lastRenderedHour_ = currentHour;

    if (!initialSummaryPrinted_) {
        printInitialSummary(grid);
        initialSummaryPrinted_ = true;
    }
    printReport(grid, colony, currentHour);
    if (mapRadius_ > 0) {
        printMap(grid, colony);
    }
}

void ConsoleViewer::printInitialSummary(const Grid& grid) {
    std::array<std::size_t, 4> counts{};
    double food = 0.0;
    for (int y = 0; y < grid.getHeight(); ++y) {
        for (int x = 0; x < grid.getWidth(); ++x) {
            const auto& cell = grid.getCell(Position(x, y));
            ++counts[static_cast<std::size_t>(cell.getType())];
            food += cell.getFoodAmount();
        }
    }
    out_ << "Grille " << grid.getWidth() << "x" << grid.getHeight()
         << " | Cases initiales : vides=" << counts[static_cast<std::size_t>(CellType::EMPTY)]
         << ", nourriture=" << counts[static_cast<std::size_t>(CellType::FOOD)]
         << ", nid=" << counts[static_cast<std::size_t>(CellType::COLONY)]
         << ", obstacles=" << counts[static_cast<std::size_t>(CellType::OBSTACLE)]
         << " | Nourriture initiale=" << food << std::endl;
}

void ConsoleViewer::printReport(const Grid& grid, const Colony& colony, int currentHour) {
    int explored = 0;
    for (int y = 0; y < grid.getHeight(); ++y) {
        for (int x = 0; x < grid.getWidth(); ++x) {
            explored += grid.getCell(Position(x, y)).isExplored();
        }
    }
    const ColonyStats& stats = colony.getStats();
    out_ << "[Jour " << currentHour / colony.getConfig().hoursPerDay << " | Heure " << currentHour << "] "
         << (colony.isQueenAlive() ? "Reine vivante" : "Reine morte")
         << " | Population " << colony.getTotalPopulation()
         << " (ouvrieres " << colony.getWorkerCount(WorkerStage::MINOR)
         << "+" << colony.getWorkerCount(WorkerStage::MAJOR)
         << ", eclaireurs " << colony.getCountByRole(AntRole::SCOUT)
         << ", soldats " << colony.getCountByRole(AntRole::SOLDIER) << ")"
         << " | Nourriture " << std::fixed << std::setprecision(3) << colony.getFoodStock()
         << " (rapportee " << std::setprecision(0) << stats.foodCollected << ")"
         << std::defaultfloat << std::setprecision(6)
         << " | Esclavagistes " << colony.getCountByRole(AntRole::SLAVER)
         << " (tues " << stats.slaversKilled << ", larves volees " << stats.larvaeStolen
         << ", sauvees " << stats.larvaeRescued << ")"
         << " | Explorees " << explored << std::endl;
}

void ConsoleViewer::printMap(const Grid& grid, const Colony& colony) {
    const Position& center = colony.getCenter();
    const int size = 2 * mapRadius_ + 1;
    std::vector<std::string> rows(size, std::string(size, ' '));
    const auto toLocal = [&](const Position& pos, int& row, int& column) {
        column = pos.getX() - center.getX() + mapRadius_;
        row = pos.getY() - center.getY() + mapRadius_;
        return row >= 0 && row < size && column >= 0 && column < size;
    };

    for (int row = 0; row < size; ++row) {
        for (int column = 0; column < size; ++column) {
            const Position pos(center.getX() + column - mapRadius_, center.getY() + row - mapRadius_);
            if (grid.isValidPosition(pos)) {
                rows[row][column] = cellSymbol(grid.getCell(pos));
            }
        }
    }

    int row = 0;
    int column = 0;
    for (const auto& ant : colony.getMembers()) {
        if (ant->isAlive() && toLocal(ant->getPosition(), row, column)) {
            rows[row][column] = antSymbol(ant->getRole());
        }
    }
    for (const auto& slaver : colony.getIntruders()) {
        if (slaver->isAlive() && toLocal(slaver->getPosition(), row, column)) {
            rows[row][column] = antSymbol(AntRole::SLAVER);
        }
    }
    if (colony.isQueenAlive() && toLocal(center, row, column)) {
        rows[row][column] = antSymbol(AntRole::QUEEN);
    }

    const std::string border(size + 2, '-');
    out_ << border << std::endl;
    for (const std::string& line : rows) {
        out_ << '|' << line << '|' << std::endl;
    }
    out_ << border << std::endl;
}

#ifdef USE_SFML

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

sf::Texture loadCroppedTexture(const std::string& path) {
    const sf::Image image(path);
    const auto size = image.getSize();
    unsigned int left = size.x;
    unsigned int top = size.y;
    unsigned int right = 0;
    unsigned int bottom = 0;
    for (unsigned int y = 0; y < size.y; ++y) {
        for (unsigned int x = 0; x < size.x; ++x) {
            if (image.getPixel({x, y}).a != 0) {
                left = std::min(left, x);
                top = std::min(top, y);
                right = std::max(right, x);
                bottom = std::max(bottom, y);
            }
        }
    }
    if (left == size.x) {
        throw std::runtime_error("Image entierement transparente : " + path);
    }
    return sf::Texture(image, false, sf::IntRect(
        {static_cast<int>(left), static_cast<int>(top)},
        {static_cast<int>(right - left + 1), static_cast<int>(bottom - top + 1)}));
}

void appendQuad(std::vector<sf::Vertex>& vertices, sf::Vector2f topLeft, sf::Vector2f size,
                sf::Color color, sf::Vector2f textureSize = {0.f, 0.f}) {
    const sf::Vector2f bottomRight = topLeft + size;
    const sf::Vertex a{topLeft, color, {0.f, 0.f}};
    const sf::Vertex b{{bottomRight.x, topLeft.y}, color, {textureSize.x, 0.f}};
    const sf::Vertex c{bottomRight, color, textureSize};
    const sf::Vertex d{{topLeft.x, bottomRight.y}, color, {0.f, textureSize.y}};
    vertices.insert(vertices.end(), {a, b, c, a, c, d});
}

sf::Color roleColor(AntRole role) {
    switch (role) {
        case AntRole::QUEEN:
            return sf::Color(241, 196, 15);
        case AntRole::WORKER:
            return sf::Color(52, 152, 219);
        case AntRole::SCOUT:
            return sf::Color(46, 204, 113);
        case AntRole::SOLDIER:
            return sf::Color(155, 89, 182);
        case AntRole::SLAVER:
            return sf::Color(231, 76, 60);
    }
    return sf::Color::White;
}

const sf::Color kCarryingColor(243, 156, 18);
const sf::Color kFogColor(10, 10, 20, 150);
const sf::Color kPanelColor(20, 20, 28, 235);
const sf::Color kTextColor(230, 230, 235);
constexpr float kPanelWidth = 330.f;
constexpr float kPanelMargin = 14.f;
constexpr std::array<int, 8> kSpeeds{1, 2, 6, 12, 24, 72, 168, 720};

std::string cellTypeName(CellType type) {
    switch (type) {
        case CellType::EMPTY:
            return "vide";
        case CellType::FOOD:
            return "nourriture";
        case CellType::COLONY:
            return "nid";
        case CellType::OBSTACLE:
            return "obstacle";
    }
    return "?";
}

std::string overlayName(OverlayMode mode) {
    switch (mode) {
        case OverlayMode::NONE:
            return "aucun";
        case OverlayMode::PHEROMONES:
            return "pheromones";
        case OverlayMode::TRAFFIC:
            return "trafic cumule";
    }
    return "?";
}

float logarithmicIntensity(double value, double maximum) {
    if (value <= 0.0 || maximum <= 0.0) {
        return 0.f;
    }
    return static_cast<float>(std::min(1.0, std::log1p(value) / std::log1p(maximum)));
}

} // namespace

SfmlViewer::SfmlViewer(int gridWidth, int gridHeight, int cellSize)
    : cellSize_(cellSize),
      textures_{sf::Texture("assets/cells/EMPTY.png"),
                sf::Texture("assets/cells/FOOD.png"),
                sf::Texture("assets/cells/NEST.png"),
                sf::Texture("assets/cells/OBSTACLE.png")},
      antTextures_{loadCroppedTexture("assets/ants/QUEEN.png"),
                   loadCroppedTexture("assets/ants/WORKER.png"),
                   loadCroppedTexture("assets/ants/SCOUT.png"),
                   loadCroppedTexture("assets/ants/SOLDIER.png"),
                   loadCroppedTexture("assets/ants/SLAVER.png")},
      font_("assets/EncodeSansExpanded-Regular.ttf"),
      text_(font_, "", 13) {
    if (gridWidth <= 0 || gridHeight <= 0 || cellSize <= 0) {
        throw std::invalid_argument("Les dimensions du rendu doivent etre positives");
    }

    const auto desktop = sf::VideoMode::getDesktopMode().size;
    const sf::Vector2u windowSize{
        std::min(1400u, desktop.x > 80 ? desktop.x - 80 : desktop.x),
        std::min(900u, desktop.y > 100 ? desktop.y - 100 : desktop.y)};
    window_.create(sf::VideoMode(windowSize), "Simulation Colonie de Fourmis");
    window_.setFramerateLimit(60);

    initializeGeometry(gridWidth, gridHeight);
}

void SfmlViewer::initializeGeometry(int width, int height) {
    gridWidth_ = width;
    gridHeight_ = height;
    const auto cellCount = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    cachedCells_.resize(cellCount);
    batchSizes_.fill(0);
    for (std::size_t batch = 0; batch < geometry_.size(); ++batch) {
        geometry_[batch].setPrimitiveType(sf::PrimitiveType::Triangles);
        // Worst-case capacity allows every cell to change type without frame allocations.
        // Only the active prefix is submitted to the GPU.
        geometry_[batch].resize(cellCount * 6);
        batchCells_[batch].resize(cellCount);
    }
    geometryInitialized_ = false;
    initializeOverlay();
    resetView();
}

void SfmlViewer::appendCell(std::size_t index, CellType type) {
    const auto batch = static_cast<std::size_t>(type);
    const auto slot = batchSizes_[batch]++;
    cachedCells_[index] = {type, slot};
    batchCells_[batch][slot] = index;

    const float left = static_cast<float>(index % static_cast<std::size_t>(gridWidth_)) * cellSize_;
    const float top = static_cast<float>(index / static_cast<std::size_t>(gridWidth_)) * cellSize_;
    const float right = left + cellSize_;
    const float bottom = top + cellSize_;
    const auto textureSize = textures_[batch].getSize();
    const float textureWidth = static_cast<float>(textureSize.x);
    const float textureHeight = static_cast<float>(textureSize.y);
    auto* vertices = &geometry_[batch][slot * 6];
    vertices[0] = {{left, top}, sf::Color::White, {0.f, 0.f}};
    vertices[1] = {{right, top}, sf::Color::White, {textureWidth, 0.f}};
    vertices[2] = {{right, bottom}, sf::Color::White, {textureWidth, textureHeight}};
    vertices[3] = vertices[0];
    vertices[4] = vertices[2];
    vertices[5] = {{left, bottom}, sf::Color::White, {0.f, textureHeight}};
}

void SfmlViewer::removeCell(std::size_t index) {
    const auto cached = cachedCells_[index];
    const auto batch = static_cast<std::size_t>(cached.type);
    const auto lastSlot = --batchSizes_[batch];
    if (cached.slot != lastSlot) {
        // Swap-delete a quad; do not rebuild an entire batch for one changed cell.
        const auto movedIndex = batchCells_[batch][lastSlot];
        batchCells_[batch][cached.slot] = movedIndex;
        cachedCells_[movedIndex].slot = cached.slot;
        for (std::size_t vertex = 0; vertex < 6; ++vertex) {
            geometry_[batch][cached.slot * 6 + vertex] = geometry_[batch][lastSlot * 6 + vertex];
        }
    }
}

void SfmlViewer::updateGeometry(const Grid& grid) {
    if (grid.getWidth() != gridWidth_ || grid.getHeight() != gridHeight_) {
        initializeGeometry(grid.getWidth(), grid.getHeight());
    }
    std::size_t index = 0;
    for (int y = 0; y < gridHeight_; ++y) {
        for (int x = 0; x < gridWidth_; ++x, ++index) {
            const auto type = grid.getCell(Position(x, y)).getType();
            if (!geometryInitialized_) {
                appendCell(index, type);
            } else if (cachedCells_[index].type != type) {
                removeCell(index);
                appendCell(index, type);
            }
        }
    }
    geometryInitialized_ = true;
}

void SfmlViewer::updateViewSize() {
    const auto windowSize = window_.getSize();
    if (windowSize.x == 0 || windowSize.y == 0) {
        return;
    }
    const sf::Vector2f window(windowSize);
    const float panelWidth = std::min(kPanelWidth, window.x / 2.f);
    const float mapAreaWidth = window.x - panelWidth;
    const float aspect = mapAreaWidth / window.y;
    const float mapWidth = static_cast<float>(gridWidth_) * cellSize_;
    const float mapHeight = static_cast<float>(gridHeight_) * cellSize_;
    const float height = std::max(mapHeight, mapWidth / aspect);
    view_.setSize({height * aspect * zoom_, height * zoom_});
    view_.setViewport(sf::FloatRect({panelWidth / window.x, 0.f}, {mapAreaWidth / window.x, 1.f}));
    panelView_ = sf::View(sf::FloatRect({0.f, 0.f}, window));
}

void SfmlViewer::resetView() {
    zoom_ = 1.f;
    dragging_ = false;
    view_.setCenter({gridWidth_ * (cellSize_ / 2.f), gridHeight_ * (cellSize_ / 2.f)});
    updateViewSize();
}

void SfmlViewer::processEvents() {
    while (const auto event = window_.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window_.close();
            return;
        }
        if (event->is<sf::Event::Resized>()) {
            updateViewSize();
            dragging_ = false;
        } else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
            handleKey(key->code);
        } else if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>()) {
            if (wheel->wheel == sf::Mouse::Wheel::Vertical) {
                const auto before = window_.mapPixelToCoords(wheel->position, view_);
                zoom_ = std::clamp(zoom_ * std::pow(1.2f, -wheel->delta), 0.02f, 4.f);
                updateViewSize();
                view_.move(before - window_.mapPixelToCoords(wheel->position, view_));
            }
        } else if (const auto* pressed = event->getIf<sf::Event::MouseButtonPressed>()) {
            if (pressed->button == sf::Mouse::Button::Left && isOverMap(pressed->position)) {
                dragging_ = true;
                previousMousePosition_ = pressed->position;
            }
        } else if (const auto* released = event->getIf<sf::Event::MouseButtonReleased>()) {
            if (released->button == sf::Mouse::Button::Left) {
                dragging_ = false;
            }
        } else if (const auto* moved = event->getIf<sf::Event::MouseMoved>()) {
            if (dragging_) {
                view_.move(window_.mapPixelToCoords(previousMousePosition_, view_)
                           - window_.mapPixelToCoords(moved->position, view_));
                previousMousePosition_ = moved->position;
            }
        } else if (event->is<sf::Event::FocusLost>() || event->is<sf::Event::MouseLeft>()) {
            dragging_ = false;
        }
    }
}

void SfmlViewer::render(const Grid& grid, const Colony& colony, int currentHour) {
    currentHour_ = currentHour;
    stepRequested_ = false;
    processEvents();
    if (!window_.isOpen()) {
        return;
    }

    updateGeometry(grid);
    if (lastTitleHour_ != currentHour) {
        window_.setTitle("Simulation Colonie de Fourmis - Heure " + std::to_string(currentHour));
        lastTitleHour_ = currentHour;
    }
    window_.clear(sf::Color(35, 35, 35));
    window_.setView(view_);
    for (std::size_t batch = 0; batch < geometry_.size(); ++batch) {
        if (batchSizes_[batch] != 0) {
            sf::RenderStates states;
            states.texture = &textures_[batch];
            window_.draw(&geometry_[batch][0], batchSizes_[batch] * 6,
                         sf::PrimitiveType::Triangles, states);
        }
    }
    if (overlayDirty_ || lastOverlayHour_ != currentHour) {
        updateOverlay(grid, colony.getConfig().pheromoneSaturation);
        lastOverlayHour_ = currentHour;
        overlayDirty_ = false;
    }
    if (overlayMode_ != OverlayMode::NONE || fogEnabled_) {
        window_.draw(overlayVertices_.data(), overlayVertices_.size(), sf::PrimitiveType::Triangles);
    }
    updateAnts(colony);
    if (!haloVertices_.empty()) {
        window_.draw(haloVertices_.data(), haloVertices_.size(), sf::PrimitiveType::Triangles);
    }
    for (std::size_t role = 0; role < antVertices_.size(); ++role) {
        if (!antVertices_[role].empty()) {
            sf::RenderStates states;
            states.texture = &antTextures_[role];
            window_.draw(antVertices_[role].data(), antVertices_[role].size(),
                         sf::PrimitiveType::Triangles, states);
        }
    }
    drawPanel(grid, colony, currentHour);
    if (pendingScreenshot_) {
        sf::Texture capture(window_.getSize());
        capture.update(window_);
        if (!capture.copyToImage().saveToFile(*pendingScreenshot_)) {
            throw std::runtime_error("Impossible d'enregistrer la capture : " + *pendingScreenshot_);
        }
        pendingScreenshot_.reset();
    }
    window_.display();
}

void SfmlViewer::requestScreenshot(const std::string& path) {
    pendingScreenshot_ = path;
}

void SfmlViewer::setOverlayMode(OverlayMode mode) {
    overlayMode_ = mode;
    overlayDirty_ = true;
}

void SfmlViewer::setFogEnabled(bool enabled) {
    fogEnabled_ = enabled;
    overlayDirty_ = true;
}

void SfmlViewer::appendAnt(AntRole role, const Position& pos, float scale, sf::Color halo) {
    const float cell = static_cast<float>(cellSize_);
    const sf::Vector2f center{(pos.getX() + 0.5f) * cell, (pos.getY() + 0.5f) * cell};
    const float haloSide = 0.8f * cell * scale;
    halo.a = 200;
    appendQuad(haloVertices_, center - sf::Vector2f{haloSide / 2.f, haloSide / 2.f}, {haloSide, haloSide}, halo);

    const auto index = static_cast<std::size_t>(role);
    const sf::Vector2f textureSize(antTextures_[index].getSize());
    const float side = cell * scale / std::max(textureSize.x, textureSize.y);
    const sf::Vector2f size{textureSize.x * side, textureSize.y * side};
    appendQuad(antVertices_[index], center - size / 2.f, size, sf::Color::White, textureSize);
}

void SfmlViewer::updateAnts(const Colony& colony) {
    haloVertices_.clear();
    for (auto& vertices : antVertices_) {
        vertices.clear();
    }
    for (const auto& ant : colony.getMembers()) {
        if (!ant->isAlive()) {
            continue;
        }
        const auto* worker = dynamic_cast<const Worker*>(ant.get());
        const sf::Color halo = worker != nullptr && worker->isCarryingFood() ? kCarryingColor : roleColor(ant->getRole());
        appendAnt(ant->getRole(), ant->getPosition(), 1.f, halo);
    }
    for (const auto& slaver : colony.getIntruders()) {
        if (slaver->isAlive()) {
            appendAnt(AntRole::SLAVER, slaver->getPosition(), 1.2f, roleColor(AntRole::SLAVER));
        }
    }
    if (colony.isQueenAlive()) {
        appendAnt(AntRole::QUEEN, colony.getCenter(), 1.5f, roleColor(AntRole::QUEEN));
    }
}

void SfmlViewer::initializeOverlay() {
    overlayVertices_.clear();
    overlayVertices_.reserve(static_cast<std::size_t>(gridWidth_) * gridHeight_ * 6);
    const float cell = static_cast<float>(cellSize_);
    for (int y = 0; y < gridHeight_; ++y) {
        for (int x = 0; x < gridWidth_; ++x) {
            appendQuad(overlayVertices_, {x * cell, y * cell}, {cell, cell}, sf::Color::Transparent);
        }
    }
    overlayDirty_ = true;
}

sf::Color SfmlViewer::overlayColor(const Grid& grid, const Position& pos, double pheromoneSaturation) const {
    const Cell& cell = grid.getCell(pos);
    if (fogEnabled_ && !cell.isExplored()) {
        return kFogColor;
    }
    if (overlayMode_ == OverlayMode::PHEROMONES) {
        const float intensity = logarithmicIntensity(cell.getPheromoneLevel(), pheromoneSaturation);
        return sf::Color(200, 40, 255, static_cast<std::uint8_t>(230.f * intensity));
    }
    if (overlayMode_ == OverlayMode::TRAFFIC && grid.getTraffic(pos) > 0) {
        const float intensity = logarithmicIntensity(grid.getTraffic(pos), grid.getMaxTraffic());
        return sf::Color(static_cast<std::uint8_t>(255.f - 75.f * intensity),
                         static_cast<std::uint8_t>(90.f * (1.f - intensity)), 0,
                         static_cast<std::uint8_t>(240.f * intensity * intensity));
    }
    return sf::Color::Transparent;
}

void SfmlViewer::updateOverlay(const Grid& grid, double pheromoneSaturation) {
    std::size_t vertex = 0;
    exploredCells_ = 0;
    for (int y = 0; y < gridHeight_; ++y) {
        for (int x = 0; x < gridWidth_; ++x) {
            const sf::Color color = overlayColor(grid, Position(x, y), pheromoneSaturation);
            exploredCells_ += grid.getCell(Position(x, y)).isExplored();
            for (std::size_t corner = 0; corner < 6; ++corner) {
                overlayVertices_[vertex++].color = color;
            }
        }
    }
}

bool SfmlViewer::isOverMap(sf::Vector2i pixel) const {
    const auto windowSize = window_.getSize();
    const float panelWidth = std::min(kPanelWidth, windowSize.x / 2.f);
    return pixel.x >= panelWidth && pixel.x < static_cast<int>(windowSize.x) &&
        pixel.y >= 0 && pixel.y < static_cast<int>(windowSize.y);
}

std::optional<Position> SfmlViewer::hoveredCell() const {
    const sf::Vector2i pixel = sf::Mouse::getPosition(window_);
    if (!window_.hasFocus() || !isOverMap(pixel)) {
        return std::nullopt;
    }
    const sf::Vector2f world = window_.mapPixelToCoords(pixel, view_);
    const Position cell(static_cast<int>(std::floor(world.x / cellSize_)),
                        static_cast<int>(std::floor(world.y / cellSize_)));
    if (cell.getX() < 0 || cell.getY() < 0 || cell.getX() >= gridWidth_ || cell.getY() >= gridHeight_) {
        return std::nullopt;
    }
    return cell;
}

std::string SfmlViewer::describeColony(const Colony& colony, int currentHour) const {
    const SimulationConfig& config = colony.getConfig();
    const int day = currentHour / config.hoursPerDay;
    const ColonyStats& stats = colony.getStats();
    const int cellCount = gridWidth_ * gridHeight_;
    std::ostringstream out;
    out << "COLONIE DE FOURMIS\n\n"
        << "Annee " << day / config.daysPerYear + 1 << "  -  Jour " << day
        << "  -  " << currentHour % config.hoursPerDay << " h\n"
        << (colony.isQueenAlive() ? "Reine vivante" : "Reine morte : simulation terminee") << "\n"
        << (paused_ ? "EN PAUSE" : "En cours") << "  -  " << kSpeeds[speedIndex_] << " h par image\n"
        << "Calque : " << overlayName(overlayMode_) << (fogEnabled_ ? " + brouillard" : "") << "\n\n"
        << "Population : " << colony.getTotalPopulation() << "\n"
        << "   Ouvrieres mineures : " << colony.getWorkerCount(WorkerStage::MINOR) << "\n"
        << "   Ouvrieres majeures : " << colony.getWorkerCount(WorkerStage::MAJOR) << "\n"
        << "   dont porteuses : " << colony.getCarryingWorkerCount() << "\n"
        << "   Eclaireurs : " << colony.getCountByRole(AntRole::SCOUT) << "\n"
        << "   Soldats : " << colony.getCountByRole(AntRole::SOLDIER) << "\n"
        << "Naissances : " << stats.births << "\n"
        << "Mortes de faim : " << stats.starvedAnts << "\n\n"
        << std::fixed << std::setprecision(3)
        << "Stock du nid : " << colony.getFoodStock() << "\n"
        << std::setprecision(0)
        << "Nourriture rapportee : " << stats.foodCollected << "\n"
        << "Cases du nid : " << colony.getColonyCells().size() << "\n"
        << "Cases explorees : " << exploredCells_ << " ("
        << 100.0 * exploredCells_ / std::max(1, cellCount) << " %)\n\n"
        << "Esclavagistes presents : " << colony.getCountByRole(AntRole::SLAVER) << "\n"
        << "   tues : " << stats.slaversKilled << "  -  enfuis : " << stats.slaversEscaped << "\n"
        << "   larves volees : " << stats.larvaeStolen << "  -  sauvees : " << stats.larvaeRescued << "\n";
    return out.str();
}

std::string SfmlViewer::describeHoveredCell(const Grid& grid, const Colony& colony) const {
    const std::optional<Position> cell = hoveredCell();
    if (!cell) {
        return "Survolez une case pour la decrire";
    }
    std::array<int, 5> occupants{};
    for (const auto& ant : colony.getMembers()) {
        if (ant->isAlive() && ant->getPosition() == *cell) {
            ++occupants[static_cast<std::size_t>(ant->getRole())];
        }
    }
    for (const auto& slaver : colony.getIntruders()) {
        if (slaver->isAlive() && slaver->getPosition() == *cell) {
            ++occupants[static_cast<std::size_t>(AntRole::SLAVER)];
        }
    }
    if (colony.isQueenAlive() && colony.getCenter() == *cell) {
        ++occupants[static_cast<std::size_t>(AntRole::QUEEN)];
    }

    const Cell& data = grid.getCell(*cell);
    std::ostringstream out;
    out << "Case (" << cell->getX() << ", " << cell->getY() << ") : " << cellTypeName(data.getType())
        << (data.isExplored() ? "" : ", inexploree") << "\n"
        << std::fixed << std::setprecision(2)
        << "   nourriture " << data.getFoodAmount() << "  -  pheromones " << data.getPheromoneLevel() << "\n"
        << "   passages " << grid.getTraffic(*cell) << "\n"
        << "   R " << occupants[0] << "  O " << occupants[1] << "  E " << occupants[2]
        << "  S " << occupants[3] << "  X " << occupants[4];
    return out.str();
}

void SfmlViewer::drawLegend(float top) {
    const std::array<std::pair<sf::Color, const char*>, 6> entries{{
        {roleColor(AntRole::QUEEN), "Reine"},
        {roleColor(AntRole::WORKER), "Ouvriere"},
        {kCarryingColor, "Ouvriere chargee"},
        {roleColor(AntRole::SCOUT), "Eclaireur"},
        {roleColor(AntRole::SOLDIER), "Soldat"},
        {roleColor(AntRole::SLAVER), "Esclavagiste"},
    }};
    panelVertices_.clear();
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const float x = kPanelMargin + (i % 2) * 150.f;
        const float y = top + (i / 2) * 20.f;
        appendQuad(panelVertices_, {x, y + 3.f}, {11.f, 11.f}, entries[i].first);
    }
    window_.draw(panelVertices_.data(), panelVertices_.size(), sf::PrimitiveType::Triangles);
    for (std::size_t i = 0; i < entries.size(); ++i) {
        text_.setString(entries[i].second);
        text_.setPosition({kPanelMargin + (i % 2) * 150.f + 18.f, top + (i / 2) * 20.f});
        window_.draw(text_);
    }
}

void SfmlViewer::drawPanel(const Grid& grid, const Colony& colony, int currentHour) {
    window_.setView(panelView_);
    const sf::Vector2f size = panelView_.getSize();
    const float panelWidth = std::min(kPanelWidth, size.x / 2.f);
    panelVertices_.clear();
    appendQuad(panelVertices_, {0.f, 0.f}, {panelWidth, size.y}, kPanelColor);
    window_.draw(panelVertices_.data(), panelVertices_.size(), sf::PrimitiveType::Triangles);

    text_.setFillColor(kTextColor);
    text_.setString(describeColony(colony, currentHour));
    text_.setPosition({kPanelMargin, kPanelMargin});
    window_.draw(text_);

    float top = kPanelMargin + text_.getLocalBounds().size.y + 24.f;
    drawLegend(top);
    top += 70.f;

    text_.setString(describeHoveredCell(grid, colony));
    text_.setPosition({kPanelMargin, top});
    window_.draw(text_);

    text_.setString("Espace : pause    N : heure suivante\n"
                    "+ / - : vitesse    P : calque    B : brouillard\n"
                    "C : capture    Origine : recentrer\n"
                    "Molette : zoom    Clic gauche : deplacer");
    text_.setPosition({kPanelMargin, size.y - text_.getLocalBounds().size.y - 2.f * kPanelMargin});
    window_.draw(text_);
}

int SfmlViewer::getStepsPerFrame() const {
    if (paused_) {
        return stepRequested_ ? 1 : 0;
    }
    return kSpeeds[speedIndex_];
}

bool SfmlViewer::isPaused() const {
    return paused_;
}

void SfmlViewer::changeSpeed(int delta) {
    const int next = static_cast<int>(speedIndex_) + delta;
    speedIndex_ = static_cast<std::size_t>(std::clamp(next, 0, static_cast<int>(kSpeeds.size()) - 1));
}

void SfmlViewer::handleKey(sf::Keyboard::Key key) {
    switch (key) {
        case sf::Keyboard::Key::Escape:
            window_.close();
            break;
        case sf::Keyboard::Key::Space:
            paused_ = !paused_;
            break;
        case sf::Keyboard::Key::N:
        case sf::Keyboard::Key::Right:
            stepRequested_ = paused_;
            break;
        case sf::Keyboard::Key::Add:
        case sf::Keyboard::Key::Equal:
        case sf::Keyboard::Key::Up:
            changeSpeed(1);
            break;
        case sf::Keyboard::Key::Subtract:
        case sf::Keyboard::Key::Hyphen:
        case sf::Keyboard::Key::Down:
            changeSpeed(-1);
            break;
        case sf::Keyboard::Key::P:
            setOverlayMode(overlayMode_ == OverlayMode::NONE ? OverlayMode::PHEROMONES
                : overlayMode_ == OverlayMode::PHEROMONES ? OverlayMode::TRAFFIC : OverlayMode::NONE);
            break;
        case sf::Keyboard::Key::B:
            setFogEnabled(!fogEnabled_);
            break;
        case sf::Keyboard::Key::C:
            requestScreenshot("capture_heure_" + std::to_string(currentHour_) + ".png");
            break;
        case sf::Keyboard::Key::Home:
            resetView();
            break;
        default:
            break;
    }
}

#endif
