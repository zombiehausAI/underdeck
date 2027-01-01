#pragma once

#include <QQuickView>
#include <functional>
#include <memory>

// A layer-shell surface that covers one screen and never takes keyboard focus. prepare is given
// the view before qml is loaded into it.
std::unique_ptr<QQuickView> layerWindow(QScreen *screen, const QString &qml,
                                        const std::function<void(QQuickView *)> &prepare);
