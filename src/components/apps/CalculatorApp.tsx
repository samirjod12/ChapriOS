import { useState } from 'react';

export function CalculatorApp() {
  const [display, setDisplay] = useState('0');
  const [prevValue, setPrevValue] = useState<number | null>(null);
  const [operator, setOperator] = useState<string | null>(null);
  const [waitingNext, setWaitingNext] = useState(false);

  const inputDigit = (digit: string) => {
    if (waitingNext) {
      setDisplay(digit);
      setWaitingNext(false);
    } else {
      setDisplay(display === '0' ? digit : display + digit);
    }
  };

  const inputDecimal = () => {
    if (waitingNext) {
      setDisplay('0.');
      setWaitingNext(false);
      return;
    }
    if (!display.includes('.')) setDisplay(display + '.');
  };

  const compute = (a: number, b: number, op: string) => {
    switch (op) {
      case '+':
        return a + b;
      case '-':
        return a - b;
      case '×':
        return a * b;
      case '÷':
        return b === 0 ? 0 : a / b;
      default:
        return b;
    }
  };

  const handleOperator = (nextOp: string) => {
    const val = parseFloat(display);
    if (prevValue === null) {
      setPrevValue(val);
    } else if (operator) {
      const res = compute(prevValue, val, operator);
      setPrevValue(res);
      setDisplay(String(Number(res.toFixed(8))));
    }
    setOperator(nextOp);
    setWaitingNext(true);
  };

  const handleEquals = () => {
    if (prevValue === null || !operator) return;
    const val = parseFloat(display);
    const res = compute(prevValue, val, operator);
    setDisplay(String(Number(res.toFixed(8))));
    setPrevValue(null);
    setOperator(null);
    setWaitingNext(true);
  };

  const clearAll = () => {
    setDisplay('0');
    setPrevValue(null);
    setOperator(null);
    setWaitingNext(false);
  };

  const keys = [
    ['C', '±', '%', '÷'],
    ['7', '8', '9', '×'],
    ['4', '5', '6', '-'],
    ['1', '2', '3', '+'],
    ['0', '.', '='],
  ];

  return (
    <div className="flex h-full flex-col bg-[#08090a] p-4 select-none">
      <div className="mb-3 rounded-lg border border-[#262b31] bg-[#14171a] p-3.5 text-right">
        <div className="h-4 font-mono text-[10px] text-zinc-500 tabular-nums">
          {prevValue !== null && operator ? `${prevValue} ${operator}` : ''}
        </div>
        <div className="mt-1 truncate font-mono text-2xl font-semibold text-white tabular-nums">
          {display}
        </div>
      </div>

      <div className="grid flex-1 grid-cols-4 gap-1.5">
        {keys.flat().map((key) => {
          const isOp = ['÷', '×', '-', '+', '='].includes(key);
          const isZero = key === '0';
          return (
            <button
              key={key}
              type="button"
              onClick={() => {
                if (key === 'C') clearAll();
                else if (key === '±') setDisplay(String(parseFloat(display) * -1));
                else if (key === '%') setDisplay(String(parseFloat(display) / 100));
                else if (key === '.') inputDecimal();
                else if (key === '=') handleEquals();
                else if (isOp) handleOperator(key);
                else inputDigit(key);
              }}
              className={`flex items-center justify-center rounded-lg border font-mono text-xs font-medium transition-colors ${
                isZero ? 'col-span-2' : ''
              } ${
                key === '='
                  ? 'bg-zinc-100 text-[#08090a] border-zinc-100 hover:bg-white'
                  : isOp
                  ? 'bg-[#1d2126] text-zinc-100 border-[#262b31] hover:border-zinc-500'
                  : 'bg-[#14171a] text-zinc-200 border-[#262b31] hover:bg-[#1d2126]'
              }`}
            >
              {key}
            </button>
          );
        })}
      </div>
    </div>
  );
}
