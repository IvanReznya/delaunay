#pragma once
#include "app_support.h"
#include "geometry/triangulation.h"
class Canvas : public QWidget {
  public:
    std::vector<QPointF> points;
    std::function<void()> changed;
    std::function<void(QPainter &)> overlay;
    int limit = -1, drag = -1;
    QColor pointColor = QColor("#2563eb");
    int answer = 2;
    explicit Canvas(QWidget *parent = nullptr) : QWidget(parent) {
        setMouseTracking(true);
    }

  protected:
    void mousePressEvent(QMouseEvent *e) override {
        if (e->button() != Qt::LeftButton)
            return;
        auto p = mousePosition(e);
        drag = -1;
        for (size_t i = 0; i < points.size(); ++i)
            if (QLineF(p, points[i]).length() < 12) {
                drag = int(i);
                return;
            }
        if (limit < 0 || int(points.size()) < limit) {
            points.push_back(p);
            if (changed)
                changed();
            update();
        }
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        if (drag < 0 || !(e->buttons() & Qt::LeftButton))
            return;
        auto p = mousePosition(e);
        points[size_t(drag)] = {std::clamp(p.x(), 0., double(width())),
                                std::clamp(p.y(), 0., double(height()))};
        if (changed)
            changed();
        update();
    }
    void mouseReleaseEvent(QMouseEvent *) override {
        drag = -1;
    }
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        canvasBackground(painter, rect());
        if (overlay)
            overlay(painter);
        for (size_t i = 0; i < points.size(); ++i) {
            QColor color = pointColor;
            if (limit == 3 && i == 2 && answer != 2)
                color = answer > 0   ? QColor("#16a34a")
                        : answer < 0 ? QColor("#dc2626")
                                     : QColor("#eab308");
            painter.setPen(QPen(color.darker(), 1));
            painter.setBrush(color);
            painter.drawEllipse(points[i], 6, 6);
            painter.setPen(QColor("#0f172a"));
            QString label = limit == 3   ? QString(i == 0   ? "A"
                                                   : i == 1 ? "B"
                                                            : "P")
                            : limit == 4 ? QString(QChar('A' + int(i)))
                                         : QString("P%1").arg(qulonglong(i + 1));
            painter.drawText(points[i] + QPointF(9, -9), label);
        }
    }
};
class TaskWindow : public QMainWindow {
  public:
    Canvas *canvas = new Canvas;
    QCheckBox *online = new QCheckBox("Онлайн-пересчёт");
    QCheckBox *circles = new QCheckBox("Описанные окружности");
    QTextBrowser *result = new QTextBrowser;
    geometry::Triangulation mesh;
    TaskWindow() {
        QVBoxLayout *controls;
        setupWindow(*this, "Триангуляция Делоне", canvas, controls);
        canvas->limit = -1;
        auto *hint = new QLabel("Левая кнопка: добавить точку.\nПотяните точку мышью для "
                                "перемещения.\n«Очистить» — начать заново.");
        hint->setWordWrap(true);
        controls->addWidget(hint);
        online->setChecked(true);
        controls->addWidget(online);
        controls->addWidget(circles);
        connect(circles, &QCheckBox::toggled, this, [this]() { canvas->update(); });
        addButton(controls, "Рассчитать", [this]() { calculate(); });
        addButton(controls, "Очистить", [this]() {
            canvas->points.clear();
            invalidate();
            result->setPlainText("Холст очищен.");
        });
        controls->addWidget(result, 1);
        canvas->changed = [this]() {
            if (online->isChecked())
                calculate();
            else {
                invalidate();
                result->setPlainText("Данные изменены. Нажмите «Рассчитать».");
            }
        };
        canvas->overlay = [this](QPainter &p) { draw(p); };
        connect(online, &QCheckBox::toggled, this, [this](bool enabled) {
            if (enabled)
                calculate();
        });
        calculate();
    }
    void invalidate() {
        mesh = {};
        canvas->update();
    }
    void calculate() {
        std::vector<geometry::Point> input;
        for (auto p : canvas->points)
            input.push_back(geometry_qt::toGeometryPoint(p));
        try {
            mesh = geometry::delaunayTriangulation(input);
            result->setPlainText(QString("Уникальных точек: %1\nТреугольников: %2\n\n%3")
                                     .arg(qulonglong(mesh.points.size()))
                                     .arg(qulonglong(mesh.triangles.size()))
                                     .arg(mesh.triangles.empty()
                                              ? "Нужно минимум три неколлинеарные точки."
                                              : "Внутри описанных окружностей нет других точек. "
                                                "Точки на окружности допустимы."));
        } catch (const std::exception &e) {
            mesh = {};
            result->setPlainText(QString("Ошибка: ") + QString::fromUtf8(e.what()));
        }
        canvas->update();
    }
    void draw(QPainter &p) {
        if (circles->isChecked()) {
            p.setPen(QPen(QColor(100, 116, 139, 120), 1, Qt::DashLine));
            p.setBrush(Qt::NoBrush);
            for (auto t : mesh.triangles) {
                auto c =
                    geometry::circumcircle(mesh.points[t[0]], mesh.points[t[1]], mesh.points[t[2]]);
                if (c.valid)
                    p.drawEllipse(geometry_qt::toQPointF(c.center), c.radius, c.radius);
            }
        }
        p.setPen(QPen(QColor("#7c3aed"), 2));
        p.setBrush(QColor(124, 58, 237, 22));
        for (auto t : mesh.triangles) {
            QPolygonF polygon;
            for (auto i : t)
                polygon << geometry_qt::toQPointF(mesh.points[i]);
            p.drawPolygon(polygon);
        }
    }
    void smokeTest() {
        for (auto p : {QPointF(120, 120), QPointF(450, 120), QPointF(450, 400), QPointF(120, 400),
                       QPointF(280, 240)})
            simulateClick(canvas, p);
        ensure(mesh.triangles.size() == 4, "triangulation via clicks");
        circles->setChecked(true);
        online->setChecked(false);
        simulateDrag(canvas, {280, 240}, {280, 260});
        ensure(mesh.triangles.empty(), "stale mesh hidden");
        calculate();
        ensure(mesh.triangles.size() == 4, "manual triangulation");
    }
};
