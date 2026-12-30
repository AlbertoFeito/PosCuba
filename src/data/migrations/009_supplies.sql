-- 009: insumos de elaboracion (stock y costo propios, nunca se venden)

-- 'sale' = se vende; 'kitchen' = insumo para elaborar (kind sigue 'closed').
ALTER TABLE products ADD COLUMN area TEXT NOT NULL DEFAULT 'sale' CHECK (area IN ('sale','kitchen'));
-- Insumo al que se pasa este producto de venta (se recuerda la ultima vez).
ALTER TABLE products ADD COLUMN supply_id INTEGER REFERENCES products(id);

-- Salidas a la cocina y traslados del mercado (el type sigue siendo 'adjust').
ALTER TABLE stock_movements ADD COLUMN flow TEXT CHECK (flow IS NULL OR flow IN ('used','moved_out','moved_in'));
ALTER TABLE stock_movements ADD COLUMN moved_with INTEGER;
