-- 007: proveedores, compras y cuentas por pagar

CREATE TABLE suppliers (
  id         INTEGER PRIMARY KEY,
  name       TEXT NOT NULL UNIQUE COLLATE NOCASE,
  phone      TEXT,
  note       TEXT,
  active     INTEGER NOT NULL DEFAULT 1,
  created_at TEXT NOT NULL DEFAULT (datetime('now','localtime'))
);

CREATE TABLE purchases (
  id            INTEGER PRIMARY KEY,
  number        INTEGER NOT NULL UNIQUE,
  supplier_id   INTEGER NOT NULL REFERENCES suppliers(id),
  invoice       TEXT,
  purchase_date TEXT NOT NULL,       -- 'yyyy-MM-dd'
  total_cents   INTEGER NOT NULL CHECK (total_cents > 0),
  status        TEXT NOT NULL DEFAULT 'completed' CHECK (status IN ('completed','voided')),
  note          TEXT,
  user_id       INTEGER NOT NULL REFERENCES users(id),
  created_at    TEXT NOT NULL DEFAULT (datetime('now','localtime')),
  voided_by     INTEGER REFERENCES users(id),
  voided_at     TEXT
);
CREATE INDEX ix_purchases_supplier ON purchases(supplier_id);
CREATE INDEX ix_purchases_date ON purchases(purchase_date);

CREATE TABLE purchase_items (
  id                  INTEGER PRIMARY KEY,
  purchase_id         INTEGER NOT NULL REFERENCES purchases(id) ON DELETE CASCADE,
  product_id          INTEGER NOT NULL REFERENCES products(id),
  product_name        TEXT NOT NULL,
  qty_milli           INTEGER NOT NULL CHECK (qty_milli > 0),
  cost_cents          INTEGER NOT NULL CHECK (cost_cents >= 0),
  line_total_cents    INTEGER NOT NULL,
  previous_cost_cents INTEGER NOT NULL,
  cost_updated        INTEGER NOT NULL DEFAULT 0 CHECK (cost_updated IN (0,1))
);
CREATE INDEX ix_pitems_purchase ON purchase_items(purchase_id);
CREATE INDEX ix_pitems_product ON purchase_items(product_id);

-- Cuenta del proveedor. Saldo = cargos - pagos - anulaciones.
CREATE TABLE supplier_entries (
  id               INTEGER PRIMARY KEY,
  supplier_id      INTEGER NOT NULL REFERENCES suppliers(id),
  kind             TEXT NOT NULL CHECK (kind IN ('charge','payment','void')),
  amount_cents     INTEGER NOT NULL CHECK (amount_cents > 0),
  purchase_id      INTEGER REFERENCES purchases(id),
  cash_movement_id INTEGER REFERENCES cash_movements(id),   -- pagos con dinero de la caja
  method           TEXT CHECK (method IS NULL OR method IN ('till','transfer','other')),
  note             TEXT,
  user_id          INTEGER NOT NULL REFERENCES users(id),
  created_at       TEXT NOT NULL DEFAULT (datetime('now','localtime'))
);
CREATE INDEX ix_sentries_supplier ON supplier_entries(supplier_id);

ALTER TABLE stock_movements ADD COLUMN purchase_id INTEGER REFERENCES purchases(id);
