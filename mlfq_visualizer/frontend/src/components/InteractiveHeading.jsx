import React, { useEffect, useState } from "react";

export default function InteractiveHeading() {
  const text1 = "Multi-Level Feedback";
  const totalChars = text1.length;

  const [typedChars, setTypedChars] = useState(0);
  const [activeIndex, setActiveIndex] = useState(-1);

  useEffect(() => {
    let current = 0;
    let interval;
    const timeout = setTimeout(() => {
      interval = setInterval(() => {
        current += 1;
        setTypedChars(current);
        if (current >= totalChars) {
          clearInterval(interval);
        }
      }, 45);
    }, 300);

    return () => {
      clearTimeout(timeout);
      clearInterval(interval);
    };
  }, [totalChars]);

  const renderText = (str) =>
    str.split("").map((char, i) => {
      const isRevealed = i < typedChars;
      const isHovered = i === activeIndex;
      const isTypingHead = i === typedChars - 1 && typedChars < totalChars;
      const isActive = isHovered || isTypingHead;

      let colorClass = "opacity-0 translate-y-4 text-slate-600";
      let glowClass = "";
      let scaleClass = "scale-90";

      if (isRevealed) {
        if (isActive) {
          colorClass = "text-fuchsia-400 opacity-100 z-10 relative";
          glowClass = "drop-shadow-[0_0_20px_rgba(232,121,249,0.8)]";
          scaleClass = "scale-[1.25] -translate-y-2";
        } else {
          colorClass = "text-white opacity-100";
          glowClass = "drop-shadow-[0_0_4px_rgba(255,255,255,0.4)]";
          scaleClass = "scale-100 translate-y-0";
        }
      }

      const transitionClass = isActive
        ? "transition-all duration-75 ease-out"
        : "transition-all duration-500 ease-out";

      return (
        <span
          key={i}
          onMouseEnter={() => setActiveIndex(i)}
          className={`inline-block cursor-default ${transitionClass} ${colorClass} ${glowClass} ${scaleClass}`}
        >
          {char === " " ? "\u00A0" : char}
        </span>
      );
    });

  return (
    <h1
      className="text-5xl md:text-7xl font-bold text-center tracking-tight mb-6 flex flex-col items-center"
      onMouseLeave={() => setActiveIndex(-1)}
    >
      <div className="block mb-2 md:mb-4">{renderText(text1)}</div>
      <div
        className={`block text-transparent bg-clip-text bg-gradient-to-r from-cyan-400 via-blue-400 to-indigo-400 drop-shadow-sm transition-all duration-1000 ease-out transform ${
          typedChars > 5 ? "opacity-100 translate-y-0" : "opacity-0 translate-y-4"
        }`}
      >
        Queue Visualizer
      </div>
    </h1>
  );
}
