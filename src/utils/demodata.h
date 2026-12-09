#pragma once

class DatabaseManager;

namespace DemoData {

bool seed(DatabaseManager *db);
void seedIfFirstLaunch(DatabaseManager *db);

}
