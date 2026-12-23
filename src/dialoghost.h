// SPDX-License-Identifier: BSD-3-Clause

#ifndef DIALOGHOST_H
#define DIALOGHOST_H

class DialogRequest;

// Shows the dialog of a request. The request finishes when the user answers or when xdg-desktop-portal closes it;
// the host must close the dialog then.
class DialogHost {
public:
    virtual ~DialogHost() = default;
    virtual void show(DialogRequest* request) = 0;
};

#endif // DIALOGHOST_H
