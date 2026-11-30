#pragma once

struct AppImpl;

// The global app, which must have been initialized.
AppImpl& the_app();
