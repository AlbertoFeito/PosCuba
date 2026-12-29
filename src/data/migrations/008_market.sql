-- 008: PosCuba Mercado (productos de elaboracion, pedidos y mermas)

-- 'closed' = producto cerrado; 'prepared' = de elaboracion (su stock son raciones).
ALTER TABLE products ADD COLUMN kind TEXT NOT NULL DEFAULT 'closed' CHECK (kind IN ('closed','prepared'));
ALTER TABLE products ADD COLUMN in_menu INTEGER NOT NULL DEFAULT 0;

-- Foto de si la linea era de elaboracion al venderla.
ALTER TABLE sale_items ADD COLUMN prepared INTEGER NOT NULL DEFAULT 0;

-- Detalle de un ajuste: raciones sumadas o merma (el type sigue siendo 'adjust').
ALTER TABLE stock_movements ADD COLUMN detail TEXT CHECK (detail IS NULL OR detail IN ('portions','waste'));

CREATE TABLE orders (
  id           INTEGER PRIMARY KEY,
  sale_id      INTEGER NOT NULL UNIQUE REFERENCES sales(id),
  order_day    TEXT NOT NULL,           -- 'yyyy-MM-dd'
  number       INTEGER NOT NULL,        -- empieza en 1 cada dia
  service      TEXT NOT NULL CHECK (service IN ('here','takeaway')),
  status       TEXT NOT NULL DEFAULT 'pending' CHECK (status IN ('pending','delivered','cancelled')),
  note         TEXT,
  created_at   TEXT NOT NULL DEFAULT (datetime('now','localtime')),
  delivered_at TEXT,
  delivered_by INTEGER REFERENCES users(id),
  UNIQUE (order_day, number)
);
CREATE INDEX ix_orders_status ON orders(status, order_day);

CREATE TABLE waste (
  id           INTEGER PRIMARY KEY,
  product_id   INTEGER NOT NULL REFERENCES products(id),
  product_name TEXT NOT NULL,
  qty_milli    INTEGER NOT NULL CHECK (qty_milli > 0),
  cost_cents   INTEGER NOT NULL,        -- costo unitario al botarlo
  total_cents  INTEGER NOT NULL,
  reason       TEXT,
  session_id   INTEGER REFERENCES cash_sessions(id),
  user_id      INTEGER NOT NULL REFERENCES users(id),
  created_at   TEXT NOT NULL DEFAULT (datetime('now','localtime'))
);
CREATE INDEX ix_waste_date ON waste(created_at);

-- La 1.6.0 pasa a tema oscuro.
UPDATE settings SET value = 'dark' WHERE key = 'theme';
