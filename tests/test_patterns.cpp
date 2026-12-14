#include "core/ImageLoader.h"
#include "patterns/decorator/BaseImageSource.h"
#include "patterns/decorator/ConcreteFilters.h"
#include "patterns/factory/FilterFactory.h"
#include "patterns/factory/StrategyFactory.h"
#include "patterns/observer/IDocumentObserver.h"
#include "patterns/observer/ImageDocument.h"
#include "patterns/strategy/ExportStrategies.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using namespace std;

using namespace pixelforge;

#define PF_CHECK(cond)                                                                         \
    do {                                                                                       \
        if (!(cond)) {                                                                         \
            cerr << "[FAIL] " << __FILE__ << ":" << __LINE__ << " -> " #cond << endl; \
            exit(1);                                                                      \
        }                                                                                      \
    } while (false)

namespace {

ImageBuffer makeTestGradient(int w = 64, int h = 48) {
    ImageBuffer img(w, h);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            img.at(x, y) = Pixel{
                static_cast<uint8_t>((x * 255) / max(1, w - 1)),
                static_cast<uint8_t>((y * 255) / max(1, h - 1)),
                128,
                255
            };
        }
    }
    return img;
}

class MockObserver final : public IDocumentObserver {
public:
    void onDocumentChanged(const DocumentEvent& event) override {
        events.push_back(event.type);
        lastSummary = event.summary;
        lastPipeline = event.pipelineDescription;
        if (event.processedImage) {
            lastProcessed = event.processedImage->clone();
        }
    }

    vector<DocumentEventType> events;
    string lastSummary;
    string lastPipeline;
    ImageBuffer lastProcessed;
};

void testDecoratorPattern() {
    ImageBuffer baseImg = makeTestGradient();
    auto base = make_shared<BaseImageSource>(baseImg, "TestGrad");

    // 1. Single decorator modifies pixels and updates describe()
    auto gray = make_shared<GrayscaleDecorator>(base, 100.0f);
    ImageBuffer grayOut = gray->render();
    PF_CHECK(!grayOut.equals(baseImg));
    PF_CHECK(gray->describe() == "TestGrad -> Grayscale(100)");

    // 2. Disabling a decorator passes image through untouched
    gray->setEnabled(false);
    PF_CHECK(gray->render().equals(baseImg));
    PF_CHECK(gray->describe() == "TestGrad -> [Grayscale OFF]");

    // 3. Order sensitivity (non-commutativity): Brightness -> Invert != Invert -> Brightness
    auto chainA = make_shared<InvertDecorator>(
        make_shared<BrightnessDecorator>(base, 40.0f), 100.0f);
    auto chainB = make_shared<BrightnessDecorator>(
        make_shared<InvertDecorator>(base, 100.0f), 40.0f);
    PF_CHECK(!chainA->render().equals(chainB->render()));
    PF_CHECK(chainA->describe() == "TestGrad -> Brightness(40) -> Invert(100)");

    cout << "[PASS] Decorator pattern tests" << endl;
}

void testFactoryPattern() {
    auto base = make_shared<BaseImageSource>(makeTestGradient(), "FactoryBase");
    const auto& catalog = FilterFactory::getCatalog();
    PF_CHECK(catalog.size() == 10);

    for (const auto& meta : catalog) {
        auto filter = FilterFactory::createDefaultFilter(meta.type, base);
        PF_CHECK(filter != nullptr);
        ImageBuffer rendered = filter->render();
        PF_CHECK(rendered.width() == 64 && rendered.height() == 48);
    }

    const auto presets = FilterFactory::getPresetNames();
    PF_CHECK(presets.size() == 4);
    for (const auto& name : presets) {
        const auto layers = FilterFactory::createPresetLayers(name);
        PF_CHECK(!layers.empty());
    }

    PF_CHECK(StrategyFactory::createEnhancer(EnhancementType::None) != nullptr);
    PF_CHECK(StrategyFactory::createEnhancer(EnhancementType::AutoLevels) != nullptr);
    PF_CHECK(StrategyFactory::createEnhancer(EnhancementType::Sharpen) != nullptr);
    PF_CHECK(StrategyFactory::createEnhancer(EnhancementType::SobelEdge) != nullptr);

    PF_CHECK(StrategyFactory::createExporter(ExportFormat::PNG) != nullptr);
    PF_CHECK(StrategyFactory::createExporter(ExportFormat::BMP) != nullptr);
    PF_CHECK(StrategyFactory::createExporter(ExportFormat::PPM) != nullptr);
    PF_CHECK(StrategyFactory::createExporter(ExportFormat::ASCII) != nullptr);

    cout << "[PASS] Factory pattern tests" << endl;
}

vector<uint8_t> readFileBytes(const filesystem::path& p) {
    ifstream in(p, ios::binary);
    PF_CHECK(in.good());
    return vector<uint8_t>(istreambuf_iterator<char>(in), istreambuf_iterator<char>());
}

void testStrategyPattern() {
    ImageBuffer base = ImageLoader::generateStudioColorChart(120, 80);

    // 1. Enhancement strategies produce distinct outputs
    ImageBuffer imgNone = base.clone();
    ImageBuffer imgAuto = base.clone();
    ImageBuffer imgSharp = base.clone();
    ImageBuffer imgSobel = base.clone();

    StrategyFactory::createEnhancer(EnhancementType::None)->apply(imgNone);
    StrategyFactory::createEnhancer(EnhancementType::AutoLevels)->apply(imgAuto);
    StrategyFactory::createEnhancer(EnhancementType::Sharpen)->apply(imgSharp);
    StrategyFactory::createEnhancer(EnhancementType::SobelEdge)->apply(imgSobel);

    PF_CHECK(imgNone.equals(base));
    PF_CHECK(!imgSobel.equals(base));
    PF_CHECK(!imgSharp.equals(imgSobel));

    // 2. Export strategies write valid format headers
    const filesystem::path outDir = filesystem::current_path() / "test_outputs";
    filesystem::create_directories(outDir);

    string err;
    {
        auto exp = StrategyFactory::createExporter(ExportFormat::BMP);
        const auto p = outDir / "sample.bmp";
        PF_CHECK(exp->exportImage(base, p.string(), err));
        const auto bytes = readFileBytes(p);
        PF_CHECK(bytes.size() > 54 && bytes[0] == 'B' && bytes[1] == 'M');
    }
    {
        auto exp = StrategyFactory::createExporter(ExportFormat::PPM);
        const auto p = outDir / "sample.ppm";
        PF_CHECK(exp->exportImage(base, p.string(), err));
        const auto bytes = readFileBytes(p);
        PF_CHECK(bytes.size() > 10 && bytes[0] == 'P' && bytes[1] == '6');
    }
    {
        auto exp = StrategyFactory::createExporter(ExportFormat::PNG);
        const auto p = outDir / "sample.png";
        PF_CHECK(exp->exportImage(base, p.string(), err));
        const auto bytes = readFileBytes(p);
        PF_CHECK(bytes.size() > 8 && bytes[0] == 0x89 && bytes[1] == 'P' && bytes[2] == 'N' && bytes[3] == 'G');
    }
    {
        auto exp = StrategyFactory::createExporter(ExportFormat::ASCII);
        const auto p = outDir / "sample.txt";
        PF_CHECK(exp->exportImage(base, p.string(), err));
        const auto bytes = readFileBytes(p);
        PF_CHECK(!bytes.empty());
    }

    cout << "[PASS] Strategy pattern tests" << endl;
}

void testObserverPattern() {
    ImageDocument doc;
    MockObserver obs1;
    MockObserver obs2;

    doc.attachObserver(&obs1);
    doc.attachObserver(&obs2);
    PF_CHECK(doc.observerCount() == 2);

    doc.setBaseImage(makeTestGradient(), "ObsScene");
    PF_CHECK(obs1.events.size() == 1 && obs2.events.size() == 1);
    PF_CHECK(obs1.events.back() == DocumentEventType::ImageLoaded);

    doc.addFilter(FilterType::Sepia, 80.0f);
    PF_CHECK(obs1.events.size() == 2 && obs2.events.size() == 2);
    PF_CHECK(obs1.lastPipeline == "ObsScene -> Sepia(80)");

    doc.setEnhancementStrategy(StrategyFactory::createEnhancer(EnhancementType::SobelEdge));
    PF_CHECK(obs1.events.size() == 3);
    PF_CHECK(!obs1.lastProcessed.equals(doc.originalImage()));

    // Detaching obs2 stops further notifications to obs2 while obs1 continues receiving
    doc.detachObserver(&obs2);
    PF_CHECK(doc.observerCount() == 1);
    doc.applyPreset("Noir Cinema");
    PF_CHECK(obs1.events.size() == 4);
    PF_CHECK(obs2.events.size() == 3);

    cout << "[PASS] Observer pattern tests" << endl;
}

}  // namespace

int main() {
    testDecoratorPattern();
    testFactoryPattern();
    testStrategyPattern();
    testObserverPattern();
    cout << "ALL TESTS PASSED" << endl;
    return 0;
}
