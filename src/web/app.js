const GRAPH_COLORS = ["#6d72e8", "#e36f85", "#32a887", "#e0a13c", "#8d66c7", "#3997c7"];

class GraphView {
  constructor(canvas) {
    this.canvas = canvas;
    this.context = canvas.getContext("2d");
    this.offset = { x: 0, y: 0 };
    this.scale = 55;
    this.graphs = [];
    this.dragging = false;
    this.lastPointer = { x: 0, y: 0 };
    this.bindEvents();
    this.resize();
  }

  get size() {
    const bounds = this.canvas.getBoundingClientRect();
    return { width: bounds.width, height: bounds.height };
  }

  toMath(screenX, screenY) {
    const { width, height } = this.size;
    return {
      x: (screenX - width / 2 - this.offset.x) / this.scale,
      y: (height / 2 + this.offset.y - screenY) / this.scale
    };
  }

  toScreen(x, y) {
    const { width, height } = this.size;
    return {
      x: width / 2 + this.offset.x + x * this.scale,
      y: height / 2 + this.offset.y - y * this.scale
    };
  }

  setGraphs(graphs) {
    this.graphs = graphs;
    this.draw();
  }

  resize() {
    const bounds = this.canvas.getBoundingClientRect();
    const pixelRatio = window.devicePixelRatio || 1;
    this.canvas.width = Math.max(1, Math.floor(bounds.width * pixelRatio));
    this.canvas.height = Math.max(1, Math.floor(bounds.height * pixelRatio));
    this.context.setTransform(pixelRatio, 0, 0, pixelRatio, 0, 0);
    this.draw();
  }

  reset() {
    this.offset = { x: 0, y: 0 };
    this.scale = 55;
    this.draw();
  }

  zoom(factor, centerX, centerY) {
    const pointBeforeZoom = this.toMath(centerX, centerY);
    this.scale = Math.max(8, Math.min(240, this.scale * factor));
    const pointAfterZoom = this.toScreen(pointBeforeZoom.x, pointBeforeZoom.y);
    this.offset.x += centerX - pointAfterZoom.x;
    this.offset.y += centerY - pointAfterZoom.y;
    this.draw();
  }

  draw() {
    if (!this.canvas.width) return;
    this.drawGrid();
    this.drawGraphs();
    document.getElementById("scale-label").textContent = (this.scale / 55).toFixed(1) + "×";
  }

  drawGrid() {
    const context = this.context;
    const { width, height } = this.size;
    context.clearRect(0, 0, width, height);
    context.fillStyle = "#fff";
    context.fillRect(0, 0, width, height);

    const step = this.scale >= 35 ? 1 : this.scale >= 12 ? 2 : 5;
    const left = this.toMath(0, 0).x;
    const right = this.toMath(width, 0).x;
    const top = this.toMath(0, 0).y;
    const bottom = this.toMath(0, height).y;
    const origin = this.toScreen(0, 0);

    context.strokeStyle = "#f0f1f6";
    context.lineWidth = 1;
    context.fillStyle = "#999baa";
    context.font = "10px system-ui";

    for (let x = Math.ceil(left / step) * step; x <= right; x += step) {
      const point = this.toScreen(x, 0);
      context.beginPath();
      context.moveTo(Math.round(point.x) + 0.5, 0);
      context.lineTo(Math.round(point.x) + 0.5, height);
      context.stroke();

      if (x !== 0) {
        context.textAlign = "center";
        context.textBaseline = "top";
        context.fillText(String(x), point.x, Math.max(4, Math.min(height - 16, origin.y + 7)));
      }
    }

    for (let y = Math.ceil(bottom / step) * step; y <= top; y += step) {
      const point = this.toScreen(0, y);
      context.beginPath();
      context.moveTo(0, Math.round(point.y) + 0.5);
      context.lineTo(width, Math.round(point.y) + 0.5);
      context.stroke();

      if (y !== 0) {
        context.textAlign = "left";
        context.textBaseline = "middle";
        context.fillText(String(y), Math.max(5, Math.min(width - 25, origin.x + 7)), point.y);
      }
    }

    context.strokeStyle = "#8c90a3";
    context.lineWidth = 1.4;
    context.beginPath();
    context.moveTo(0, origin.y);
    context.lineTo(width, origin.y);
    context.moveTo(origin.x, 0);
    context.lineTo(origin.x, height);
    context.stroke();
  }

  drawGraphs() {
    if (!window.mathReady) return;

    const context = this.context;
    const { width, height } = this.size;

    this.graphs.forEach(graph => {
      context.beginPath();
      context.strokeStyle = graph.color;
      context.lineWidth = 2.2;

      let isDrawing = false;
      let previousY = null;

      for (let screenX = 0; screenX <= width; screenX += 1.5) {
        const x = this.toMath(screenX, 0).x;
        const y = Module.calculate(graph.expression, x);
        const point = this.toScreen(x, y);
        const isVisible = Number.isFinite(y) && Math.abs(point.y) < height * 8;
        const hasJump = previousY !== null && Math.abs(point.y - previousY) > height * 0.8;

        if (!isVisible || hasJump) {
          isDrawing = false;
          previousY = null;
          continue;
        }

        if (isDrawing) context.lineTo(screenX, point.y);
        else {
          context.moveTo(screenX, point.y);
          isDrawing = true;
        }

        previousY = point.y;
      }

      context.stroke();
    });
  }

  bindEvents() {
    this.canvas.addEventListener("wheel", event => {
      event.preventDefault();
      const bounds = this.canvas.getBoundingClientRect();
      this.zoom(event.deltaY < 0 ? 1.12 : 1 / 1.12,
        event.clientX - bounds.left, event.clientY - bounds.top);
    }, { passive: false });

    this.canvas.addEventListener("pointerdown", event => {
      this.dragging = true;
      this.lastPointer = { x: event.clientX, y: event.clientY };
      this.canvas.setPointerCapture(event.pointerId);
    });

    this.canvas.addEventListener("pointermove", event => {
      if (!this.dragging) return;
      this.offset.x += event.clientX - this.lastPointer.x;
      this.offset.y += event.clientY - this.lastPointer.y;
      this.lastPointer = { x: event.clientX, y: event.clientY };
      this.draw();
    });

    this.canvas.addEventListener("pointerup", () => this.dragging = false);
    this.canvas.addEventListener("pointercancel", () => this.dragging = false);
    window.addEventListener("resize", () => this.resize());
  }
}

class ExpressionList {
  constructor(container, colors) {
    this.container = container;
    this.colors = colors;
  }

  add(value = "") {
    const row = document.createElement("div");
    row.className = "expression-row";

    const marker = document.createElement("span");
    marker.className = "expression-color";
    marker.style.setProperty("--graph-color", this.colors[this.container.children.length % this.colors.length]);

    const input = document.createElement("input");
    input.className = "expression-input";
    input.value = value;
    input.placeholder = "Например: x^2";
    input.setAttribute("aria-label", "Выражение");

    const removeButton = document.createElement("button");
    removeButton.className = "remove-expression";
    removeButton.textContent = "×";
    removeButton.title = "Удалить";

    row.append(marker, input, removeButton);
    this.container.append(row);

    return { row, input, removeButton };
  }

  getValues() {
    return [...this.container.querySelectorAll(".expression-input")]
      .map(input => input.value.trim())
      .filter(Boolean);
  }

  clear() {
    this.container.replaceChildren();
  }
}

class ExpressionHistory {
  constructor(container, onSelect) {
    this.container = container;
    this.onSelect = onSelect;
    this.items = [];
  }

  add(expressions) {
    expressions.forEach(expression => {
      if (this.items[0] !== expression) this.items.unshift(expression);
    });
    this.items = this.items.slice(0, 12);
    this.render();
  }

  render() {
    this.container.replaceChildren();

    if (!this.items.length) {
      const empty = document.createElement("p");
      empty.className = "empty-history";
      empty.textContent = "Здесь появятся ваши выражения";
      this.container.append(empty);
      return;
    }

    this.items.forEach(expression => {
      const button = document.createElement("button");
      button.className = "history-item";
      button.textContent = expression;
      button.addEventListener("click", () => this.onSelect(expression));
      this.container.append(button);
    });
  }
}

class CalculatorApp {
  constructor() {
    this.graph = new GraphView(document.getElementById("graph"));
    this.expressionList = new ExpressionList(
      document.getElementById("expressions"), GRAPH_COLORS
    );
    this.history = new ExpressionHistory(
      document.getElementById("history-list"),
      expression => this.restoreExpression(expression)
    );

    this.bindInterface();
  }

  bindInterface() {
    document.getElementById("add-expression").addEventListener("click", () => {
      this.expressionList.add();
    });

    document.getElementById("plot-all").addEventListener("click", () => this.plot());

    document.getElementById("zoom-in").addEventListener("click", () => {
      const { width, height } = this.graph.size;
      this.graph.zoom(1.2, width / 2, height / 2);
    });

    document.getElementById("zoom-out").addEventListener("click", () => {
      const { width, height } = this.graph.size;
      this.graph.zoom(1 / 1.2, width / 2, height / 2);
    });

    document.getElementById("reset-view").addEventListener("click", () => {
      this.graph.reset();
    });

    document.querySelectorAll(".example").forEach(button => {
      button.addEventListener("click", () => {
        this.expressionList.add(button.dataset.value);
        this.plot();
      });
    });

    document.getElementById("expressions").addEventListener("click", event => {
      if (event.target.classList.contains("remove-expression")) {
        event.target.closest(".expression-row").remove();
        this.plot();
      }
    });

    document.getElementById("expressions").addEventListener("keydown", event => {
      if (event.key === "Enter" && event.target.classList.contains("expression-input")) {
        this.plot();
      }
    });
  }

  plot() {
    if (!window.mathReady) {
      this.setStatus("Математический модуль ещё загружается");
      return;
    }

    const expressions = this.expressionList.getValues();
    const graphs = [];

    expressions.forEach((value, index) => {
      const expression = value.replace(/^y\s*=\s*/i, "");
      const testValue = Module.calculate(expression, 0.37);

      if (!Number.isNaN(testValue) || this.looksLikeDomainLimitedFunction(expression)) {
        graphs.push({
          expression,
          color: GRAPH_COLORS[index % GRAPH_COLORS.length]
        });
      }
    });

    this.graph.setGraphs(graphs);
    this.history.add(expressions);
    this.setStatus(graphs.length
      ? `Готово! Графиков: ${graphs.length}`
      : "Не получилось прочитать формулу. Проверьте скобки и знаки, например 2*x");
  }

  looksLikeDomainLimitedFunction(expression) {
    return /^(sqrt|log|ln)\s*\(/.test(expression);
  }

  restoreExpression(expression) {
    this.expressionList.clear();
    this.expressionList.add(expression);
    this.plot();
  }

  setStatus(message) {
    document.getElementById("graph-status").textContent = message;
  }

  start() {
    this.expressionList.add("sin(x)");
    this.plot();
  }
}

let calculator;

function startCalculator() {
  calculator = new CalculatorApp();
  calculator.start();
}

window.addEventListener("math-ready", () => {
  if (calculator) calculator.plot();
});

window.addEventListener("load", () => {
  if (window.mathReady) startCalculator();
  else {
    const originalReady = Module.onRuntimeInitialized;
    Module.onRuntimeInitialized = function () {
      if (originalReady) originalReady();
      startCalculator();
    };
  }
});
