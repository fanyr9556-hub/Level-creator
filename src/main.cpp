#include <Geode/Geode.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <algorithm>
#include <sstream>
#include <unordered_set>
#include <vector>

using namespace geode::prelude;

class $modify(MiEditor, LevelEditorLayer) {
    struct Fields {
        std::vector<Ref<GameObject>> ultimos;
    };
};

class $modify(PegarPauseLayer, EditorPauseLayer) {
    void customSetup() {
        EditorPauseLayer::customSetup();

        auto win = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});

        auto pegar = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Pegar"), this,
            menu_selector(PegarPauseLayer::onPegar));
        pegar->setPosition({win.width / 2 - 55.f, 25.f});
        menu->addChild(pegar);

        auto deshacer = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Deshacer"), this,
            menu_selector(PegarPauseLayer::onDeshacer));
        deshacer->setPosition({win.width / 2 + 55.f, 25.f});
        menu->addChild(deshacer);

        this->addChild(menu, 100);
    }

    static void deco(std::string& s, int& total, int id, float col, float fila,
                     float tam, float rot, int canal) {
        if (total >= 19990) return;
        s += fmt::format("1,{},2,{},3,{},6,{},32,{},21,{},24,-3,121,1;",
            id, col * 30 + 15, fila * 30 + 15, rot, tam, canal);
        total++;
    }

    static void decorar(std::string& s, int& total, int fin) {
        int colores[5][3] = {
            {40, 20, 90}, {10, 70, 110}, {100, 20, 70},
            {20, 90, 60}, {110, 50, 10}
        };

        for (int col = 0, n = 0; col <= fin && total < 19900; col += 40, n++) {
            auto c = colores[n % 5];
            int canales[6] = {1000, 1001, 1, 2, 3, 4};
            float brillo[6] = {1.f, 0.6f, 2.3f, 1.8f, 1.4f, 0.5f};
            for (int k = 0; k < 6; k++) {
                s += fmt::format("1,899,2,{},3,{},7,{},8,{},9,{},10,1,23,{};",
                    col * 30 + 15, 465 + k * 30,
                    std::min(255, int(c[0] * brillo[k])),
                    std::min(255, int(c[1] * brillo[k])),
                    std::min(255, int(c[2] * brillo[k])),
                    canales[k]);
                total++;
            }
        }

        for (int col = 8; col <= fin && total < 19900; col += 8) {
            s += fmt::format(
                "1,1006,2,{},3,645,7,180,8,180,9,255,45,0.05,46,0.05,47,0.4,51,1000;",
                col * 30 + 15);
            total++;
        }

        for (int col = 0; col <= fin; col += 2) {
            int alto = 1 + (col * 7 / 2) % 4;
            for (int f = 0; f < alto; f++) deco(s, total, 1, col, f, 2.f, 0, 4);
            int cuelga = 1 + (col * 5 / 2) % 3;
            for (int f = 0; f < cuelga; f++) deco(s, total, 1, col, 12 - f, 1.f, 0, 4);
        }

        for (int col = 10; col <= fin; col += 22) {
            deco(s, total, 88, col, 6 + col % 3, 2.2f, 0, 3);
        }

        for (int col = 4; col <= fin; col += 7) {
            int fila = 4 + (col * 3) % 6;
            deco(s, total, 1, col, fila, 1.1f, 45, 2);
            deco(s, total, 1, col, fila, 0.6f, 45, 4);
            deco(s, total, 1, col + 3, fila + 2, 0.25f, 45, 1);
        }
    }

    void onPegar(CCObject*) {
        auto texto = geode::utils::clipboard::read();
        std::string objetos;
        int total = 0;

        auto raw = texto.find("RAW:");
        auto inicio = texto.find("CG:");

        if (raw != std::string::npos) {
            objetos = texto.substr(raw + 4);
            total = std::count(objetos.begin(), objetos.end(), ';');
            if (total > 20000) total = 0;
        }
        else if (inicio != std::string::npos) {
            std::istringstream entrada(texto.substr(inicio + 3));
            std::string parte;
            int fin = 0;

            while (total < 18000 && std::getline(entrada, parte, ';')) {
                std::string extra;
                auto barra = parte.find('|');
                if (barra != std::string::npos) {
                    extra = parte.substr(barra + 1);
                    parte = parte.substr(0, barra);
                    while (!extra.empty() && (extra.back() == '\n' ||
                           extra.back() == '\r' || extra.back() == ' ')) {
                        extra.pop_back();
                    }
                }

                std::istringstream datos(parte);
                std::vector<float> v;
                std::string campo;
                while (std::getline(datos, campo, ',')) {
                    std::istringstream numero(campo);
                    float x;
                    if (!(numero >> x)) break;
                    v.push_back(x);
                }
                if (v.size() < 3 || v[0] < 1) continue;

                float defecto[] = {0, 0, 0, 0, 1, 1, 1, 1, 1};
                while (v.size() < 9) v.push_back(defecto[v.size()]);

                for (int i = 0; i < v[5] && total < 18000; i++) {
                    for (int j = 0; j < v[6] && total < 18000; j++) {
                        float col = v[1] + i * v[7];
                        float fila = v[2] + j * v[8];
                        fin = std::max(fin, static_cast<int>(col));
                        objetos += fmt::format("1,{},2,{},3,{},6,{},32,{}",
                            static_cast<int>(v[0]), col * 30 + 15,
                            fila * 30 + 15, v[3], v[4]);
                        if (v[0] == 1 && extra.empty()) objetos += ",21,1";
                        if (!extra.empty()) objetos += "," + extra;
                        objetos += ";";
                        total++;
                    }
                }
            }
            if (total > 0) decorar(objetos, total, fin);
        }

        if (total == 0) {
            FLAlertLayer::create("Error", "No hay un codigo valido copiado.", "OK")->show();
            return;
        }

        auto editor = static_cast<MiEditor*>(m_editorLayer);
        editor->m_fields->ultimos.clear();

        auto creados = editor->createObjectsFromString(objetos, false, false);
        if (creados) {
            for (auto obj : CCArrayExt<GameObject*>(creados)) {
                editor->m_fields->ultimos.push_back(obj);
            }
        }
        Notification::create(fmt::format("{} objetos creados", total))->show();
    }

    void onDeshacer(CCObject*) {
        auto editor = static_cast<MiEditor*>(m_editorLayer);
        auto& lista = editor->m_fields->ultimos;
        if (lista.empty()) {
            Notification::create("Nada que deshacer")->show();
            return;
        }
        // Solo borra los que todavia existen en el nivel
        std::unordered_set<GameObject*> existentes;
        for (auto obj : CCArrayExt<GameObject*>(editor->m_objects)) {
            existentes.insert(obj);
        }
        for (auto& obj : lista) {
            if (existentes.count(obj.data())) editor->removeObject(obj, true);
        }
        lista.clear();
        Notification::create("Pegado eliminado")->show();
    }
};
