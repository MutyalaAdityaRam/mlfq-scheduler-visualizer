/** @type {import('tailwindcss').Config} */
export default {
  content: ["./index.html", "./src/**/*.{js,jsx,ts,tsx}"],
  theme: {
    extend: {
      boxShadow: {
        glass: "0 24px 80px rgba(2, 6, 23, 0.45)",
        neon: "0 0 30px rgba(6, 182, 212, 0.18)"
      },
      keyframes: {
        grow: {
          from: { transform: "scaleX(0)", opacity: "0" },
          to: { transform: "scaleX(1)", opacity: "1" }
        },
        fadeUp: {
          from: { opacity: "0", transform: "translateY(18px)" },
          to: { opacity: "1", transform: "translateY(0)" }
        }
      },
      animation: {
        grow: "grow 0.6s ease forwards",
        "fade-up": "fadeUp 0.6s ease forwards"
      }
    }
  },
  plugins: []
};
