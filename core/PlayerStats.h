#ifndef PLAYERSTATS_H
#define PLAYERSTATS_H

struct PlayerStats
{
    int wins = 0;
    int losses = 0;
    int ties = 0;

    int getTotalGames() const
    {
        return wins + losses + ties;
    }

    double getWinPercentage() const
    {
        if (getTotalGames() == 0) {
            return 0.0;
        }

        return 100.0 * wins / getTotalGames();
    }

    double getLossPercentage() const
    {
        if (getTotalGames() == 0) {
            return 0.0;
        }

        return 100.0 * losses / getTotalGames();
    }

    double getTiePercentage() const
    {
        if (getTotalGames() == 0) {
            return 0.0;
        }

        return 100.0 * ties / getTotalGames();
    }
};

#endif