import re
import csv
from pathlib import Path

import numpy as np

# --- Параметры фильтров (сопоставимое запаздывание) ---
MA_WINDOW = 10  # окно скользящего среднего: запаздывание (N-1)/2 = 4.5 отсчёта
ES_ALPHA = 0.18  # коэффициент ES: запаздывание (1-a)/a ~ 4.6 отсчёта

ROOT = Path(__file__).resolve().parent.parent  # корень lab2/


def read_series(path: Path) -> list[dict]:
    """Парсит md-таблицу сырых данных, возвращает список строк-словарей.
    Строки меток времени Serial Monitor, шапки и разделители пропускаются."""
    rows = []
    for line in path.read_text(encoding='utf-8').splitlines():
        cells = [c.strip() for c in line.split('|')]
        # строка данных: | N | t | n | U | R |
        if len(cells) >= 6 and re.fullmatch(r'\d+', cells[1]):
            rows.append(
                {
                    'N': int(cells[1]),
                    't_ms': int(cells[2]),
                    'n': int(cells[3]),
                    'U': float(cells[4]),
                    'R': float(cells[5]),
                }
            )
    return rows


def moving_average(x: np.ndarray, window: int) -> np.ndarray:
    """Каузальное MA: выход = среднее последних `window` отсчётов.
    Первые (window-1) значений — NaN: окно ещё не заполнено."""
    n = len(x)
    out = np.full(n, np.nan)
    if n < window:
        return out
    cumsum = np.cumsum(np.insert(x, 0, 0.0))
    out[window - 1 :] = (cumsum[window:] - cumsum[:-window]) / window
    return out


def exp_smooth(x: np.ndarray, alpha: float) -> np.ndarray:
    """ES: S_i = a*x_i + (1-a)*S_{i-1}, старт с первого измерения."""
    s = np.empty_like(x, dtype=float)
    s[0] = x[0]
    for i in range(1, len(x)):
        s[i] = alpha * x[i] + (1 - alpha) * s[i - 1]
    return s


def sigma(x: np.ndarray) -> float:
    """СКО (несмещённая оценка)."""
    return float(np.std(x, ddof=1))


def plateau_index(filtered: np.ndarray, plateau_level: float, tol: float = 1.5) -> int:
    """Первый индекс (с нуля), после которого фильтр уже не отклоняется
    от плато больше чем на tol ед. АЦП."""
    dev = np.abs(filtered - plateau_level)
    bad = np.where(dev > tol)[0]
    return int(bad[-1]) + 1 if len(bad) else 0


def step_metrics(raw: np.ndarray, ma: np.ndarray, es: np.ndarray):
    """Метрики ступеньки. Запаздывание: насколько позже сырого сигнала
    фильтр пересекает середину перепада. Уровни берутся по стабильным
    участкам: до перехода — первые 30 замеров, после — последние 25."""
    before = float(np.mean(raw[:30]))
    after = float(np.mean(raw[75:]))
    half = (before + after) / 2.0

    above = np.where(raw > half)[0]
    raw_cross = int(above[0])  # индекс с нуля

    def filt_cross(f: np.ndarray) -> int:
        idx = np.where(f[raw_cross:] > half)[0]
        return int(idx[0] + raw_cross) if len(idx) else -1

    ma_cross = filt_cross(ma)
    es_cross = filt_cross(es)

    return {
        'before': before,
        'after': after,
        'half': half,
        'raw_cross': raw_cross,
        'ma_cross': ma_cross,
        'es_cross': es_cross,
        'ma_delay': ma_cross - raw_cross,
        'es_delay': es_cross - raw_cross,
        'raw_plateau': plateau_index(raw, after),
        'ma_plateau': plateau_index(ma, after),
        'es_plateau': plateau_index(es, after),
    }


def max_lag(raw: np.ndarray, filtered: np.ndarray) -> float:
    """Максимальное отставание фильтра от сырого сигнала во время перехода
    (по модулю, в ед. АЦП). NaN-участок MA (незаполненное окно) исключается."""
    mask = ~np.isnan(filtered)
    return float(np.max(np.abs(raw[mask] - filtered[mask])))


def save_csv(path: Path, rows: list[dict], ma: np.ndarray, es: np.ndarray):
    """Сырые данные + оба фильтра построчно, выровненные по N."""
    with open(path, 'w', newline='', encoding='utf-8') as f:
        w = csv.writer(f, delimiter=';')
        w.writerow(['N', 't_ms', 'raw_ADC', 'MA10_ADC', 'ES_a0.18_ADC'])
        for i, r in enumerate(rows):
            w.writerow(
                [
                    r['N'],
                    r['t_ms'],
                    r['n'],
                    '' if np.isnan(ma[i]) else f'{ma[i]:.2f}',
                    f'{es[i]:.2f}',
                ]
            )


def main():
    data_dir = ROOT / 'data'

    static_rows = read_series(data_dir / 'Серия_1_статика.md')
    step_rows = read_series(data_dir / 'Серия_2_ступень.md')
    static = np.array([r['n'] for r in static_rows], dtype=float)
    step = np.array([r['n'] for r in step_rows], dtype=float)

    if len(static_rows) != 100 or len(step_rows) != 100:
        print(
            f'ВНИМАНИЕ: ожидалось по 100 замеров, распознано '
            f'{len(static_rows)} и {len(step_rows)}'
        )

    # --- Фильтрация обеих серий ---
    ma_s = moving_average(static, MA_WINDOW)
    es_s = exp_smooth(static, ES_ALPHA)
    ma_d = moving_average(step, MA_WINDOW)
    es_d = exp_smooth(step, ES_ALPHA)

    # --- Сохранение результатов ---
    save_csv(data_dir / 'Результаты_фильтрации_статика.csv', static_rows, ma_s, es_s)
    save_csv(data_dir / 'Результаты_фильтрации_ступень.csv', step_rows, ma_d, es_d)

    # --- Метрики: статика ---
    sig_raw = sigma(static)
    sig_ma = sigma(ma_s[MA_WINDOW - 1 :])  # участок с заполненным окном
    sig_es = sigma(es_s)
    print('=' * 60)
    print('Серия 1 (статика): подавление джиттера')
    print(f'  Среднее сырого сигнала: {np.mean(static):.2f} ед. АЦП')
    print(f'  СКО сырое:              {sig_raw:.2f} ед. АЦП')
    print(
        f'  СКО после MA({MA_WINDOW}):        {sig_ma:.2f} ед. АЦП '
        f'(-{100 * (1 - sig_ma / sig_raw):.1f}%)'
    )
    print(
        f'  СКО после ES(a={ES_ALPHA}):       {sig_es:.2f} ед. АЦП '
        f'(-{100 * (1 - sig_es / sig_raw):.1f}%)'
    )

    # --- Метрики: ступенька (нумерация замеров с единицы) ---
    m = step_metrics(step, ma_d, es_d)
    print('=' * 60)
    print('Серия 2 (ступенька): реакция фильтров')
    print(f'  Уровень до / после: {m["before"]:.1f} / {m["after"]:.1f} ед. АЦП')
    print(f'  Середина перепада:  {m["half"]:.1f} ед. АЦП')
    print(
        f'  Пересечение середины: сырой замер {m["raw_cross"] + 1}, '
        f'MA {m["ma_cross"] + 1}, ES {m["es_cross"] + 1}'
    )
    print(f'  Запаздывание: MA {m["ma_delay"]} отсч., ES {m["es_delay"]} отсч.')
    print(
        f'  Выход на плато (±1.5 ед.): сырой замер {m["raw_plateau"] + 1}, '
        f'MA {m["ma_plateau"] + 1}, ES {m["es_plateau"] + 1}'
    )
    print(
        f'  Макс. отставание в переходе: MA {max_lag(step, ma_d):.0f}, '
        f'ES {max_lag(step, es_d):.0f} ед. АЦП'
    )
    print('=' * 60)
    print('CSV сохранены в data/')


if __name__ == '__main__':
    main()
