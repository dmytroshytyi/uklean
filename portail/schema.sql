-- Author : Dmytro Shytyi , date 22:12:2026
-- Seules les empreintes des secrets d'accès sont indexées.
CREATE TABLE IF NOT EXISTS inscription (
  id TEXT PRIMARY KEY,
  etape INTEGER NOT NULL CHECK(etape BETWEEN 1 AND 4),
  version TEXT NOT NULL,
  fin INTEGER NOT NULL,
  purge INTEGER NOT NULL,
  profil TEXT NOT NULL,
  git TEXT UNIQUE,
  recu TEXT UNIQUE,
  CHECK ((etape=4 AND git IS NOT NULL AND recu IS NOT NULL)
    OR (etape<4 AND git IS NULL AND recu IS NULL))
);
CREATE INDEX IF NOT EXISTS expiration ON inscription(purge);
-- Une seule date de maintenance, sans identifiant de visiteur.
CREATE TABLE IF NOT EXISTS entretien (
  service TEXT PRIMARY KEY,
  derniere_purge INTEGER NOT NULL
);
