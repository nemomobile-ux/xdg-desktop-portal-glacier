// SPDX-License-Identifier: BSD-3-Clause

#ifndef QMLDIALOGHOST_H
#define QMLDIALOGHOST_H

#include "dialoghost.h"

#include <QQmlEngine>

// Shows each request in its own Glacier window (QML module Glacier.Portal)
class QmlDialogHost : public DialogHost {
public:
    QmlDialogHost();
    void show(DialogRequest* request) override;

private:
    QQmlEngine m_engine;
};

#endif // QMLDIALOGHOST_H
