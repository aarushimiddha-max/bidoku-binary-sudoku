let timerInterval;
let seconds = 0;

let solutionBoard = [];
let currentSize = 4;

let rowTargets = [];
let colTargets = [];

function startTimer() {
  clearInterval(timerInterval);
  timerInterval = setInterval(() => {
    seconds++;
    const min = Math.floor(seconds / 60);
    const sec = seconds % 60;
    document.getElementById("timer").innerText =
      `${min}:${sec < 10 ? "0" : ""}${sec}`;
  }, 1000);
}

function setMessage(text, color) {
  const msg = document.getElementById("resultMessage");
  msg.innerText = text;
  msg.style.color = color;
}

function makePuzzleMask(size) {
  const hidePercent = (size === 4) ? 0.55 : 0.70;

  const mask = Array.from({ length: size }, () => Array(size).fill(false));
  for (let i = 0; i < size; i++) {
    for (let j = 0; j < size; j++) {
      mask[i][j] = Math.random() > hidePercent;
    }
  }
  mask[0][0] = false;
  return mask;
}

function getGridValues() {
  const inputs = [...document.querySelectorAll(".cell")];
  const grid = [];
  let k = 0;

  for (let i = 0; i < currentSize; i++) {
    grid[i] = [];
    for (let j = 0; j < currentSize; j++) {
      const v = inputs[k++].value;
      grid[i][j] = (v === "0" || v === "1") ? v : "";
    }
  }
  return grid;
}

function clearInvalidMarks() {
  document.querySelectorAll(".cell").forEach(c => c.classList.remove("invalid"));
}

function markCellInvalid(i, j) {
  const idx = i * currentSize + j;
  const cell = document.querySelectorAll(".cell")[idx];
  if (cell && !cell.readOnly) cell.classList.add("invalid");
}

function validateNoTriples(grid) {
  const n = currentSize;

  // rows
  for (let i = 0; i < n; i++) {
    for (let j = 0; j < n - 2; j++) {
      const a = grid[i][j], b = grid[i][j + 1], c = grid[i][j + 2];
      if (a && a === b && b === c) {
        markCellInvalid(i, j);
        markCellInvalid(i, j + 1);
        markCellInvalid(i, j + 2);
        return false;
      }
    }
  }

  // cols
  for (let j = 0; j < n; j++) {
    for (let i = 0; i < n - 2; i++) {
      const a = grid[i][j], b = grid[i + 1][j], c = grid[i + 2][j];
      if (a && a === b && b === c) {
        markCellInvalid(i, j);
        markCellInvalid(i + 1, j);
        markCellInvalid(i + 2, j);
        return false;
      }
    }
  }

  return true;
}

function validateCounts(grid) {
  const n = currentSize;
  const half = n / 2;

  for (let i = 0; i < n; i++) {
    let r0 = 0, r1 = 0, rE = 0;
    let c0 = 0, c1 = 0, cE = 0;

    for (let j = 0; j < n; j++) {
      const rv = grid[i][j];
      const cv = grid[j][i];

      if (rv === "0") r0++; else if (rv === "1") r1++; else rE++;
      if (cv === "0") c0++; else if (cv === "1") c1++; else cE++;
    }

    if (r0 > half || r1 > half) { for (let j = 0; j < n; j++) markCellInvalid(i, j); return false; }
    if (c0 > half || c1 > half) { for (let k = 0; k < n; k++) markCellInvalid(k, i); return false; }

    if (rE === 0 && r0 !== half) { for (let j = 0; j < n; j++) markCellInvalid(i, j); return false; }
    if (cE === 0 && c0 !== half) { for (let k = 0; k < n; k++) markCellInvalid(k, i); return false; }
  }

  return true;
}

function validateRulesAndPaint() {
  const grid = getGridValues();
  clearInvalidMarks();

  // ✅ Only these 2 rules now (so backend pattern won’t break instantly)
  const ok1 = validateNoTriples(grid);
  const ok2 = validateCounts(grid);

  return ok1 && ok2;
}

function isFullyFilled() {
  const inputs = document.querySelectorAll(".cell");
  for (const c of inputs) {
    if (c.value !== "0" && c.value !== "1") return false;
  }
  return true;
}

/* ===== HINT SYSTEM ===== */
function bitsToDec(bitsArray) {
  return parseInt(bitsArray.join(""), 2);
}

function buildTargetsFromSolution() {
  rowTargets = [];
  colTargets = [];

  for (let i = 0; i < currentSize; i++) {
    rowTargets.push(bitsToDec(solutionBoard[i].map(x => String(x))));
  }

  for (let j = 0; j < currentSize; j++) {
    const colBits = [];
    for (let i = 0; i < currentSize; i++) colBits.push(String(solutionBoard[i][j]));
    colTargets.push(bitsToDec(colBits));
  }
}

function renderHints() {
  const hintsDiv = document.getElementById("hints");

  const rowHtml = rowTargets.map((v, i) => `<li>Row ${i+1} = ${v}</li>`).join("");
  const colHtml = colTargets.map((v, i) => `<li>Col ${i+1} = ${v}</li>`).join("");

  hintsDiv.innerHTML = `
    <div>
      <b>Rows</b>
      <ul class="hintList">${rowHtml}</ul>
    </div>
    <div>
      <b>Columns</b>
      <ul class="hintList">${colHtml}</ul>
    </div>
  `;
}

function submitGame() {
  const rulesOk = validateRulesAndPaint();
  if (!rulesOk) {
    setMessage("❌ Rule violation. Check highlighted cells.", "red");
    return;
  }

  if (!isFullyFilled()) {
    setMessage("⚠ Fill all cells before submitting.", "orange");
    return;
  }

  const grid = getGridValues();

  for (let i = 0; i < currentSize; i++) {
    const rowDec = bitsToDec(grid[i]);
    if (rowDec !== rowTargets[i]) {
      setMessage(`❌ Row ${i+1} doesn't match its hint.`, "red");
      return;
    }
  }

  for (let j = 0; j < currentSize; j++) {
    const colBits = [];
    for (let i = 0; i < currentSize; i++) colBits.push(grid[i][j]);
    const colDec = bitsToDec(colBits);

    if (colDec !== colTargets[j]) {
      setMessage(`❌ Column ${j+1} doesn't match its hint.`, "red");
      return;
    }
  }

  clearInterval(timerInterval);
  setMessage(`✅ Correct! Solved in ${document.getElementById("timer").innerText}`, "#00ff99");
}

function loadBoard(size) {
  currentSize = size;
  setMessage("", "#8ffcff");

  fetch(`/cgi-bin/sudoku.cgi?size=${size}`)
    .then(res => res.json())
    .then(data => {
      solutionBoard = data.board;

      buildTargetsFromSolution();
      renderHints();

      const grid = document.getElementById("grid");
      grid.innerHTML = "";
      grid.style.gridTemplateColumns = `repeat(${size}, 50px)`;

      const fixed = makePuzzleMask(size);

      for (let i = 0; i < size; i++) {
        for (let j = 0; j < size; j++) {
          const input = document.createElement("input");
          input.className = "cell";
          input.maxLength = 1;

          if (fixed[i][j]) {
            input.value = solutionBoard[i][j];
            input.readOnly = true;
            input.style.background = "#002b36";
          } else {
            input.value = "";
            input.readOnly = false;

            input.addEventListener("input", () => {
              if (input.value !== "0" && input.value !== "1") input.value = "";
              validateRulesAndPaint();
            });
          }

          grid.appendChild(input);
        }
      }

      validateRulesAndPaint();
    });
}

function restartGame() {
  clearInterval(timerInterval);
  seconds = 0;
  document.getElementById("timer").innerText = "00:00";
  setMessage("", "#8ffcff");
  loadBoard(currentSize);
  startTimer();
}

window.onload = () => {
  const diff = document.getElementById("difficulty");

  diff.addEventListener("change", () => {
    currentSize = parseInt(diff.value, 10);
    restartGame();
  });

  document.getElementById("submitBtn").addEventListener("click", submitGame);
  document.getElementById("restartBtn").addEventListener("click", restartGame);

  currentSize = parseInt(diff.value, 10);
  loadBoard(currentSize);
  startTimer();
};