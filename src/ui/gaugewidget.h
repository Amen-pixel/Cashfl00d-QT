#pragma once
#include <QWidget>

class GaugeWidget : public QWidget
{
    Q_OBJECT

public:
    explicit GaugeWidget(QWidget *parent = nullptr);

    void setScore(int score, const QString &label);
    QSize sizeHint() const override { return QSize(190, 200); }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int m_score = 0;
    QString m_label;
};
